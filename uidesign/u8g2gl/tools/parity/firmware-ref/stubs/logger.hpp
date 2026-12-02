/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/stubs/logger.hpp
 * Description: The logging macros, as no-ops: the reference draws, it does not log.
 */
#ifndef LOGGER_HPP
#define LOGGER_HPP
#define LOG_INFO(tag, msg) (void)0
#define LOG_WARN(tag, msg) (void)0
#define LOG_ERROR(tag, msg) (void)0
#define LOG_DEBUG(tag, msg) (void)0
#define LOG_VERBOSE(tag, msg) (void)0
#endif
