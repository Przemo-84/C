#pragma once


#define _GLIBCXX_LONG_DOUBLE_ALT128_COMPAT

void handle_signal_terminate(int signal_num);

void sendError_callback(int signal_num);

void * mainApp_commands(bool console_mode_enable);

