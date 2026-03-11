/*
 * options.c -- functions for processing command-line options and arguments
 *
 * Copyright (C) 2011 Hugo Villeneuve <hugo@hugovil.com>
 *
 * This file is released under the GPLv2
 */

#if HAVE_CONFIG_H
#  include "config.h"
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <argp.h>
#include <stdarg.h> /* va_start */
#include <linux/rtc.h>

#if STDC_HEADERS
#  include <string.h>
#elif HAVE_STRINGS_H
#  include <strings.h>
#endif

#include "options.h"

#define STREQ(s1, s2) (strcmp ((s1), (s2)) == 0)

const char *argp_program_version = PACKAGE_VERSION;
const char *argp_program_bug_address = PACKAGE_BUGREPORT;

/*
 * Program documentation.
 * Adjacent string constants are concatenated as one string constant.
 */
static const char str_doc[] = PACKAGE_NAME " -- " PACKAGE_DESCRIPTION;

/* How many non-option arguments we accept. */
#define ARGS_COUNT 0

/* A description of the non-option arguments we accept. */
static const char args_doc[] = "";

/*
 * Define integer key provided by the usage option to the option parser as a
 * non-ASCII character, so that it doesn't display a short option.
 */
#define USAGE_KEY 0x123

#define ARGP_BSM_STR							\
	"    disabled RTC_BSM_DISABLED\n"				\
	"    direct   RTC_BSM_DIRECT\n"					\
	"    level    RTC_BSM_LEVEL\n"					\
	"    standby  RTC_BSM_STANDBY"

#define ARGP_BATLOW_STR				\
	"    enabled\n"				\
	"    disabled"

/* The options we understand. */
static struct argp_option argp_options[] = {
	{"bsm",   'b', "value",   OPTION_ARG_OPTIONAL, "Get/Set Backup Switch Mode (BSM):", 0},
	{0,       0,   0,         0,                   ARGP_BSM_STR, 0},
	{"clear", 'c', 0,         0, "Clear \"voltage low\" event", 0},
	{"dev",   'd', "path",    0, "RTC device path (optional)", 0},
	{"lowbat",'l', "value",   OPTION_ARG_OPTIONAL, "Get/Set Battery low voltage detection:", 0},
	{0,       0,   0,         0,                   ARGP_BATLOW_STR, 0},
	{"test",  'x', 0,         0, "Test RTC", 0},
	{"time",  't', 0,         0, "Get RTC time", 0},
	{"voltage-level", 'v', 0, 0, "Get battery backup voltage level", 0},
	/*
	 * Add -h manually; OPTION_HIDDEN prevents it from appearing twice in --help.
	 * This must be listed after all other options, to prevent an empty line.
	 */
	{NULL, 'h', 0, OPTION_HIDDEN, "Give this help list", -1},
	{ 0 }
};

struct options_t options;

/* Log error message. */
void log_err(const char *format, ...)
{
        FILE *stream = stderr;
        va_list ap;

        va_start(ap, format);
        (void) vfprintf(stream, format, ap);
        va_end(ap);
}

/* Log error message and exits with error code. */
void log_fail(const char *format, ...)
{
        va_list ap;

        va_start(ap, format);
	log_err(format, ap);
        va_end(ap);

        exit(EXIT_FAILURE);
}

static void
decode_bsm(char *arg, struct argp_state *state)
{
	if (STREQ(arg, "disabled")) {
		options.bsm_arg = RTC_BSM_DISABLED;
	} else if (STREQ(arg, "direct")) {
		options.bsm_arg = RTC_BSM_DIRECT;
	} else if (STREQ(arg, "level")) {
		options.bsm_arg = RTC_BSM_LEVEL;
	} else if (STREQ(arg, "standby")) {
		options.bsm_arg = RTC_BSM_STANDBY;
	} else {
		log_fail("Unknown BSM value: %s\n", arg);
		argp_usage(state);
	}
}

static void
decode_batlow(char *arg, struct argp_state *state)
{
	if (STREQ(arg, "enabled")) {
		options.batlow_arg = RTC_BATTERY_LOW_DETECT_ENABLED;
	} else if (STREQ(arg, "disabled")) {
		options.batlow_arg = RTC_BATTERY_LOW_DETECT_DISABLED;
	} else {
		log_fail("Unknown battery low detection value: %s\n", arg);
		argp_usage(state);
	}
}

/* Parse a single option. */
static error_t
parse_opt(int key, char *arg, struct argp_state *state)
{
	switch (key) {
	case 'b':
		options.bsm = true;
		if (arg)
			decode_bsm(arg, state);
		break;
	case 'c':
		options.clear = true;
		break;
	case 'd':
		options.rtc_path = arg;
		break;
	case 'h':
		/* ARGP_HELP_STD_HELP prints the full help and exits the program */
		argp_state_help(state, state->out_stream, ARGP_HELP_STD_HELP);
		break;
	case ARGP_KEY_ARG:
		/* We do not support any arguments after the options. */
		argp_usage(state);
		break;
	case 'l':
		options.batlow = true;
		if (arg)
			decode_batlow(arg, state);
		break;
	case 't':
		options.time = true;
		break;
	case 'x':
		options.test = true;
		break;
	case 'v':
		options.vl_backup = true;
		break;
	default:
		return ARGP_ERR_UNKNOWN;
	}

	return 0;
}

/* Our argp parser. */
static struct argp argp = {argp_options, parse_opt, args_doc, str_doc,
			   NULL, NULL, NULL};

/* Initializes the different options passed as arguments on the command line. */
int parse_command_line_options(int argc, char *argv[])
{
	error_t rc;

	/* Setting default values. */
	bzero(&options, sizeof(struct options_t));
	options.rtc_path = "/dev/rtc0";
	options.bsm_arg = -1;
	options.batlow_arg = -1;

	/* Parse our arguments. */
	rc = argp_parse(&argp, argc, argv, 0, 0, NULL);
	if (rc != 0)
		log_fail("Failed to parse command line arguments\n");

	return rc;
}
