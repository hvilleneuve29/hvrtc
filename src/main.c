/*
 * Released under the GNU General Public License, version 2,
 *
 * Based on "Real Time Clock Driver Test/Example Program"
 * Copyright (C) 1996, Paul Gortmaker.
 *
 * Copyright (C) 2020 Hugo Villeneuve <hugo@hugovil.com>
 */

#include "config.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/limits.h>
#include <linux/rtc.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "options.h"

extern struct options_t options;

static int rtc_param_get_batlow(int fd)
{
	const char *mode;
	struct rtc_param par;
	int ret;

	par.param = RTC_PARAM_BATTERY_LOW_DETECT;
	ret = ioctl(fd, RTC_PARAM_GET, &par);
	if (ret < 0) {
		perror("get RTC_PARAM_BATTERY_LOW_DETECT");
		return ret;
	}

	switch (par.uvalue) {
	case RTC_BATTERY_LOW_DETECT_DISABLED:
		mode = "disabled";
		break;
	case RTC_BATTERY_LOW_DETECT_ENABLED:
		mode = "enabled";
		break;
	default:
		mode = "unknown";
		break;
	};

	printf("Battery low detection: %s\n", mode);

	return 0;
}

static int rtc_param_set_batlow(int fd, int value)
{
	struct rtc_param par;
	int ret;

	par.param = RTC_PARAM_BATTERY_LOW_DETECT;
	par.uvalue = value;

	ret = ioctl(fd, RTC_PARAM_SET, &par);
	if (ret < 0) {
		perror("get RTC_PARAM_BATTERY_LOW_DETECT");
		return ret;
	}

	return 0;
}

static int rtc_param_get_bsm(int fd)
{
	const char *mode;
	struct rtc_param par;
	int ret;

	par.param = RTC_PARAM_BACKUP_SWITCH_MODE;
	ret = ioctl(fd, RTC_PARAM_GET, &par);
	if (ret < 0) {
		perror("get RTC_PARAM_BACKUP_SWITCH_MODE");
		return ret;
	}

	switch (par.uvalue) {
	case RTC_BSM_DISABLED:
		mode = "disabled";
		break;
	case RTC_BSM_DIRECT:
		mode = "direct";
		break;
	case RTC_BSM_LEVEL:
		mode = "level";
		break;
	case RTC_BSM_STANDBY:
		mode = "standby";
		break;
	default:
		mode = "unknown";
		break;
	};

	printf("Backup switch mode: %s\n", mode);

	return 0;
}

static int rtc_param_set_bsm(int fd, int value)
{
	struct rtc_param par;
	int ret;

	par.param = RTC_PARAM_BACKUP_SWITCH_MODE;
	par.uvalue = value;

	ret = ioctl(fd, RTC_PARAM_SET, &par);
	if (ret < 0) {
		perror("set RTC_PARAM_BACKUP_SWITCH_MODE");
		return ret;
	}

	return 0;
}

static int rtc_param_get_vl_backup(int fd)
{
	const char *prefix = "Backup voltage:";
	unsigned long tmp;
	int voltage_good;
	int ret;

	ret = ioctl(fd, RTC_VL_READ, &tmp);
	if (ret < 0) {
		perror("get RTC_VL_READ");
		return ret;
	}

	voltage_good = true;

	if (tmp & RTC_VL_DATA_INVALID) {
		printf("%s too low, RTC data is invalid\n", prefix);
		voltage_good = false;
	}

	if (tmp & RTC_VL_BACKUP_LOW) {
		printf("%s low, check/replace RTC battery\n", prefix);
		voltage_good = false;
	}

	if (tmp & RTC_VL_BACKUP_EMPTY) {
		printf("%s empty or not present\n", prefix);
		voltage_good = false;
	}

	if (tmp & RTC_VL_ACCURACY_LOW) {
		printf("%s low, RTC accuracy is reduced\n", prefix);
		voltage_good = false;
	}

	if (voltage_good)
		printf("%s good\n", prefix);

	if (tmp & RTC_VL_BACKUP_SWITCH)
		printf("%s switchover event detected\n", prefix);

	return 0;
}

static int rtc_param_clear_vl_backup(int fd)
{
	struct rtc_param par;
	int ret;

	ret = ioctl(fd, RTC_VL_CLR, &par);
	if (ret < 0) {
		perror("get RTC_VL_CLR");
		return ret;
	}

	return 0;
}

/* Read the RTC time/date */
static int rtc_get_time(int fd, struct rtc_time *rtc_tm)
{
	int rc;

	rc = ioctl(fd, RTC_RD_TIME, rtc_tm);
	if (rc == -1) {
		perror("RTC_RD_TIME ioctl");
		return -errno;
	}

	printf("Current RTC date/time: %04d-%02d-%02d %02d:%02d:%02d\n",
	       rtc_tm->tm_year + 1900, rtc_tm->tm_mon + 1, rtc_tm->tm_mday,
	       rtc_tm->tm_hour, rtc_tm->tm_min, rtc_tm->tm_sec);

	return 0;
}

static int rtc_test_uie(int fd)
{
	unsigned long data;
	int irqcount = 0;
	int rc;
	int i;

	/* Turn on update interrupts (one per second) */
	rc = ioctl(fd, RTC_UIE_ON, 0);
	if (rc == -1) {
		if (errno == ENOTTY) {
			fprintf(stderr, "Update IRQs not supported\n");
			return 0;
		}
		perror("RTC_UIE_ON ioctl");
		return -errno;
	}

	printf("Counting 5 update (1/sec) interrupts from %s:", options.rtc_path);
	fflush(stdout);

	for (i = 1; i < 6; i++) {
		/* This read will block */
		rc = read(fd, &data, sizeof(unsigned long));
		if (rc == -1) {
			printf("\n");
			perror("read");
			return -errno;
		}

		printf(" %d", i);
		fflush(stdout);
		irqcount++;
	}

	printf("\n");

	printf("Again, using select(2) from %s:", options.rtc_path);
	fflush(stdout);

	for (i = 1; i < 6; i++) {
		struct timeval tv = {5, 0};     /* 5 second timeout on select */
		fd_set readfds;
		FD_ZERO(&readfds);
		FD_SET(fd, &readfds);
		/* The select will wait until an RTC interrupt happens. */
		rc = select(fd+1, &readfds, NULL, NULL, &tv);
		if (rc == -1) {
			printf("\n");
		        perror("select");
		        return -errno;
		}

		/* This read won't block unlike the select-less case above. */
		rc = read(fd, &data, sizeof(unsigned long));
		if (rc == -1) {
			printf("\n");
		        perror("read");
		        return -errno;
		}

		printf(" %d", i);
		fflush(stdout);
		irqcount++;
	}

	printf("\n");

	/* Turn off update interrupts */
	rc = ioctl(fd, RTC_UIE_OFF, 0);
	if (rc == -1) {
		perror("RTC_UIE_OFF ioctl");
		return -errno;
	}

	return 0;
}

static int rtc_test_read(int fd)
{
	struct rtc_time rtc_tm;
	unsigned long data;
	int rc;

	rc = rtc_get_time(fd, &rtc_tm);
	if (rc < 0)
		return rc;

	/* Read the RTC time/date */
	rc = ioctl(fd, RTC_RD_TIME, &rtc_tm);
	if (rc == -1) {
		perror("RTC_RD_TIME ioctl");
		return -errno;
	}

	printf("Current RTC date/time: %d-%d-%d, %02d:%02d:%02d\n",
	       rtc_tm.tm_mday, rtc_tm.tm_mon + 1, rtc_tm.tm_year + 1900,
	       rtc_tm.tm_hour, rtc_tm.tm_min, rtc_tm.tm_sec);

	/* Set the alarm to 5 sec in the future, and check for rollover */
	rtc_tm.tm_sec += 5;
	if (rtc_tm.tm_sec >= 60) {
		rtc_tm.tm_sec %= 60;
		rtc_tm.tm_min++;
	}

	if (rtc_tm.tm_min == 60) {
		rtc_tm.tm_min = 0;
		rtc_tm.tm_hour++;
	}

	if (rtc_tm.tm_hour == 24)
		rtc_tm.tm_hour = 0;

	rc = ioctl(fd, RTC_ALM_SET, &rtc_tm);
	if (rc == -1) {
		if (errno == ENOTTY) {
			fprintf(stderr, "Alarm IRQs not supported\n");
			return 0;
		}
		perror("RTC_ALM_SET ioctl");
		return -errno;
	}

	/* Read the current alarm settings */
	rc = ioctl(fd, RTC_ALM_READ, &rtc_tm);
	if (rc == -1) {
		perror("RTC_ALM_READ ioctl");
		return -errno;
	}

	printf("Alarm time: %02d:%02d:%02d\n",
	       rtc_tm.tm_hour, rtc_tm.tm_min, rtc_tm.tm_sec);

	/* Enable alarm interrupts */
	rc = ioctl(fd, RTC_AIE_ON, 0);
	if (rc == -1) {
		perror("RTC_AIE_ON ioctl");
		return -errno;
	}

	printf("Waiting 5 seconds for alarm... ");
	fflush(stdout);

	/* This blocks until the alarm ring causes an interrupt */
	rc = read(fd, &data, sizeof(unsigned long));
	if (rc == -1) {
		printf("\n");
		perror("read");
		return -errno;
	}

	printf("Ok: Alarm rang\n");

	/* Disable alarm interrupts */
	rc = ioctl(fd, RTC_AIE_OFF, 0);
	if (rc == -1) {
		perror("RTC_AIE_OFF ioctl");
		return -errno;
	}

	return 0;
}

static int rtc_test_pie(int fd)
{
	unsigned long data;
	unsigned long tmp;
	int rc;
	unsigned int i;

	/* Read periodic IRQ rate */
	rc = ioctl(fd, RTC_IRQP_READ, &tmp);
	if (rc == -1) {
		/* not all RTCs support periodic IRQs */
		if (errno == ENOTTY) {
			printf("No periodic IRQ support\n");
			return -errno;
		}
		perror("RTC_IRQP_READ ioctl");
		return -errno;
	}

	printf("Periodic IRQ rate is %ldHz\n", tmp);

	printf("Counting 20 interrupts at:");
	fflush(stdout);

	/* The frequencies 128Hz, 256Hz, ... 8192Hz are only allowed for root. */
	for (tmp = 2; tmp <= 64; tmp *= 2) {
		rc = ioctl(fd, RTC_IRQP_SET, tmp);
		if (rc == -1) {
			/* not all RTCs can change their periodic IRQ rate */
			if (errno == ENOTTY) {
				printf("\n");
				printf("Periodic IRQ rate is fixed\n");
				return -errno;
			}
			perror("RTC_IRQP_SET ioctl");
			return -errno;
		}

		printf("\n");
		printf("%ldHz:\t", tmp);
		fflush(stdout);

		/* Enable periodic interrupts */
		rc = ioctl(fd, RTC_PIE_ON, 0);
		if (rc == -1) {
			printf("\n");
			perror("RTC_PIE_ON ioctl");
			return -errno;
		}

		for (i = 1; i < 21; i++) {
			/* This blocks */
			rc = read(fd, &data, sizeof(unsigned long));
			if (rc == -1) {
				printf("\n");
				perror("read");
				return -errno;
			}
			printf(" %d", i);
			fflush(stdout);
		}

		/* Disable periodic interrupts */
		rc = ioctl(fd, RTC_PIE_OFF, 0);
		if (rc == -1) {
			printf("\n");
			perror("RTC_PIE_OFF ioctl");
			return -errno;
		}
	}

	printf("\n");

	return 0;
}

static int rtc_test(int fd)
{
	int rc;

	printf("RTC test:\n");

	rc = rtc_test_uie(fd);
	if (rc)
		return rc;

	rc = rtc_test_read(fd);
	if (rc)
		return rc;

	rc = rtc_test_pie(fd);
	if (rc)
		return rc;

	return 0;
}

int
main(int argc, char **argv)
{
	int rc;
	int fd;

	rc = parse_command_line_options(argc, argv);
	if (rc)
		exit(EXIT_FAILURE);

	fd = open(options.rtc_path, O_RDONLY);
	if (fd ==  -1) {
		perror(options.rtc_path);
		exit(errno);
	}

	if (options.bsm) {
		if (options.bsm_arg >= 0) {
			rc = rtc_param_set_bsm(fd, options.bsm_arg);
			if (rc < 0)
				exit(rc);
		} else {
			rc = rtc_param_get_bsm(fd);
			if (rc < 0)
				exit(rc);
		}
	}

	if (options.batlow) {
		if (options.batlow_arg >= 0) {
			rc = rtc_param_set_batlow(fd, options.batlow_arg);
			if (rc < 0)
				exit(rc);
		} else {
			rc = rtc_param_get_batlow(fd);
			if (rc < 0)
				exit(rc);
		}
	}

	if (options.vl_backup) {
		rc = rtc_param_get_vl_backup(fd);
		if (rc < 0)
			exit(rc);
	}

	if (options.clear) {
		rc = rtc_param_clear_vl_backup(fd);
		if (rc < 0)
			exit(rc);
	}

	if (options.time) {
		struct rtc_time rtc_tm;

		rc = rtc_get_time(fd, &rtc_tm);
		if (rc < 0)
			exit(rc);
	}

	if (options.test) {
		rc = rtc_test(fd);
		if (rc < 0)
			exit(rc);
	}

	close(fd);

	return 0;
}
