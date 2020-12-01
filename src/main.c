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

	printf("Set backup switch mode to: $%02X\n", value);

	ret = ioctl(fd, RTC_PARAM_SET, &par);
	if (ret < 0) {
		perror("set RTC_PARAM_BACKUP_SWITCH_MODE");
		return ret;
	}

	return 0;
}

int
main(int argc, char **argv)
{
	int rc;
	int i, fd, retval, irqcount = 0;
	unsigned long tmp, data;
	struct rtc_time rtc_tm;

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
			retval = rtc_param_set_bsm(fd, options.bsm_arg);
			if (retval < 0)
				exit(retval);
		} else {
			retval = rtc_param_get_bsm(fd);
			if (retval < 0)
				exit(retval);
		}
	}

	printf("RTC test\n");

	/* Test for backup conditions */
	retval = ioctl(fd, RTC_VL_READ, &tmp);
	if (retval < 0) {
		fprintf(stderr, "\n...RTC_VL_READ ioctl not supported.\n");
	} else {
		fprintf(stderr, "RTC_VL_READ: $%02lX\n", tmp);

		if (tmp & RTC_VL_BACKUP_LOW)
			fprintf(stderr, "Backup low voltage detected, check/replace RTC battery\n");

		if (tmp & RTC_VL_BACKUP_SWITCH)
			fprintf(stderr, "Backup switchover happened\n");

		if (tmp & RTC_VL_DATA_INVALID)
			fprintf(stderr, "Voltage too low, RTC data is invalid\n");
	}

	/* Turn on update interrupts (one per second) */
	retval = ioctl(fd, RTC_UIE_ON, 0);
	if (retval == -1) {
		if (errno == ENOTTY) {
			fprintf(stderr,
				"\n...Update IRQs not supported.\n");
			goto test_READ;
		}
		perror("RTC_UIE_ON ioctl");
		exit(errno);
	}
	fprintf(stderr, "Counting 5 update (1/sec) interrupts from reading %s:",
			options.rtc_path);
	fflush(stderr);
	for (i=1; i<6; i++) {
		/* This read will block */
		retval = read(fd, &data, sizeof(unsigned long));
		if (retval == -1) {
			perror("read");
			exit(errno);
		}
		fprintf(stderr, " %d",i);
		fflush(stderr);
		irqcount++;
	}
	fprintf(stderr, "\nAgain, from using select(2) on /dev/rtc:");
	fflush(stderr);
	for (i=1; i<6; i++) {
		struct timeval tv = {5, 0};     /* 5 second timeout on select */
		fd_set readfds;
		FD_ZERO(&readfds);
		FD_SET(fd, &readfds);
		/* The select will wait until an RTC interrupt happens. */
		retval = select(fd+1, &readfds, NULL, NULL, &tv);
		if (retval == -1) {
		        perror("select");
		        exit(errno);
		}
		/* This read won't block unlike the select-less case above. */
		retval = read(fd, &data, sizeof(unsigned long));
		if (retval == -1) {
		        perror("read");
		        exit(errno);
		}
		fprintf(stderr, " %d",i);
		fflush(stderr);
		irqcount++;
	}
	/* Turn off update interrupts */
	retval = ioctl(fd, RTC_UIE_OFF, 0);
	if (retval == -1) {
		perror("RTC_UIE_OFF ioctl");
		exit(errno);
	}
test_READ:
	/* Read the RTC time/date */
	retval = ioctl(fd, RTC_RD_TIME, &rtc_tm);
	if (retval == -1) {
		perror("RTC_RD_TIME ioctl");
		exit(errno);
	}
	fprintf(stderr, "\n\nCurrent RTC date/time is %d-%d-%d, %02d:%02d:%02d.\n",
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
	retval = ioctl(fd, RTC_ALM_SET, &rtc_tm);
	if (retval == -1) {
		if (errno == ENOTTY) {
			fprintf(stderr,
				"\n...Alarm IRQs not supported.\n");
			goto test_PIE;
		}
		perror("RTC_ALM_SET ioctl");
		exit(errno);
	}
	/* Read the current alarm settings */
	retval = ioctl(fd, RTC_ALM_READ, &rtc_tm);
	if (retval == -1) {
		perror("RTC_ALM_READ ioctl");
		exit(errno);
	}
	fprintf(stderr, "Alarm time now set to %02d:%02d:%02d.\n",
		rtc_tm.tm_hour, rtc_tm.tm_min, rtc_tm.tm_sec);

	/* Enable alarm interrupts */
	retval = ioctl(fd, RTC_AIE_ON, 0);
	if (retval == -1) {
		perror("RTC_AIE_ON ioctl");
		exit(errno);
	}
	fprintf(stderr, "Waiting 5 seconds for alarm...");
	fflush(stderr);
	/* This blocks until the alarm ring causes an interrupt */
	retval = read(fd, &data, sizeof(unsigned long));
	if (retval == -1) {
		perror("read");
		exit(errno);
	}
	irqcount++;
	fprintf(stderr, " okay. Alarm rang.\n");
	/* Disable alarm interrupts */
	retval = ioctl(fd, RTC_AIE_OFF, 0);
	if (retval == -1) {
		perror("RTC_AIE_OFF ioctl");
		exit(errno);
	}
test_PIE:
	/* Read periodic IRQ rate */
	retval = ioctl(fd, RTC_IRQP_READ, &tmp);
	if (retval == -1) {
		/* not all RTCs support periodic IRQs */
		if (errno == ENOTTY) {
			fprintf(stderr, "\nNo periodic IRQ support\n");
			goto done;
		}
		perror("RTC_IRQP_READ ioctl");
		exit(errno);
	}
	fprintf(stderr, "\nPeriodic IRQ rate is %ldHz.\n", tmp);
	fprintf(stderr, "Counting 20 interrupts at:");
	fflush(stderr);
	/* The frequencies 128Hz, 256Hz, ... 8192Hz are only allowed for root. */
	for (tmp=2; tmp<=64; tmp*=2) {
		retval = ioctl(fd, RTC_IRQP_SET, tmp);
		if (retval == -1) {
			/* not all RTCs can change their periodic IRQ rate */
			if (errno == ENOTTY) {
				fprintf(stderr,
					"\n...Periodic IRQ rate is fixed\n");
				goto done;
			}
			perror("RTC_IRQP_SET ioctl");
			exit(errno);
		}
		fprintf(stderr, "\n%ldHz:\t", tmp);
		fflush(stderr);
		/* Enable periodic interrupts */
		retval = ioctl(fd, RTC_PIE_ON, 0);
		if (retval == -1) {
			perror("RTC_PIE_ON ioctl");
			exit(errno);
		}
		for (i=1; i<21; i++) {
			/* This blocks */
			retval = read(fd, &data, sizeof(unsigned long));
			if (retval == -1) {
				perror("read");
				exit(errno);
			}
			fprintf(stderr, " %d",i);
			fflush(stderr);
			irqcount++;
		}
		/* Disable periodic interrupts */
		retval = ioctl(fd, RTC_PIE_OFF, 0);
		if (retval == -1) {
			perror("RTC_PIE_OFF ioctl");
			exit(errno);
		}
	}
done:
	close(fd);

	return 0;
}
