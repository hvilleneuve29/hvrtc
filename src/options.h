/*
 * options.h
 *
 * Copyright (C) 1999 Hugo Villeneuve <hugo@hugovil.com>
 *
 * This file is released under the GPLv2
 */

#ifndef OPTIONS_H
#define OPTIONS_H 1

#include <stdint.h>

#define PACKAGE_COPYRIGHT "(c) Hugo Villeneuve"

#define PACKAGE_DESCRIPTION "RTC configuration/query tool"

/*
 * Temporary: from kernel headers.
 * Remove once kernel headers incorporate these:
 */
#ifndef RTC_PARAM_BATTERY_LOW_DETECT
#define RTC_PARAM_BATTERY_LOW_DETECT 3
#define RTC_BATTERY_LOW_DETECT_DISABLED	0
#define RTC_BATTERY_LOW_DETECT_ENABLED	1
#endif

struct options_t {
	char *rtc_path;
	int bsm;
	int bsm_arg;
	int vl_backup;
	int clear;
	int test;
	int time;
	int batlow;
	int batlow_arg;
};

int parse_command_line_options(int argc, char *argv[]);

#endif /* OPTIONS_H */
