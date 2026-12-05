/*
 * uart_cli.c
 *
 *  Created on: May 30, 2025
 *      Author: Ashish Bansal
 */

/* -- Standard Library -- */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <settings_task.hpp>
#include <stdlib.h>
#include <atomic>
#include <cctype>

/* -- STM32 Library -- */
#include "usart.h"
#include "stm32f4xx_ll_usart.h"

/* -- FreeRTOS Library -- */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* -- User Library -- */
#include "uart_cli.hpp"

#include "InterfaceIO.h"
#include "InterfaceStream.h"
#include "cli_.h"
#include "ipc_task.h"
#include "imu_task.hpp"
#include "algo_task.hpp"

/* -- Extern Variables -- */
extern UART_HandleTypeDef hUSART1;
volatile QueueHandle_t User_Uart_Queue;
volatile QueueHandle_t UsbCdcRxQueue;
extern volatile QueueHandle_t CliToIpcQueue;
extern TaskHandle_t CpuMonitorHandler;
extern TaskHandle_t IPC_Taskhandle;

extern IpcQueueCom IpcCom;

extern std::atomic<imu_sampling_modes> printSamples;
extern std::atomic<Algo_Out> cliAlgoRequest;
extern QueueHandle_t cliPrintSampleQ;
extern QueueHandle_t cliAlgoQ;

/* -- Function Declarations -- */

/* Extracts the first integer found in `src_string`, returns it, and sets `length` to number of characters consumed. */
long extract_number_from_string(const char *src_string, size_t *length);

/* Print a list of all registered CLI commands and their descriptions. */
static inline void list_commands(InterfaceIO *Io, const char*);

/* Display CPU usage and free stack of all tasks, either once or continuously until ENTER is pressed. */
void cpu_monitor(InterfaceIO *Io, const char*);

static inline void display_time(InterfaceIO *Io, const char*);

/* Wifi Handler */
void wifi_cmd_handler(InterfaceIO *IO, const char* arguments);
void wifi_handler(InterfaceIO *IO, const char* arguments);

/* Mqtt Handler */
void mqtt_cmd_handler(InterfaceIO *IO, const char* arguments);
void mqtt_handler(InterfaceIO *IO, const char* arguments);

/* clear screen */
void clear_screen(InterfaceIO *IO, const char* arguments);

/* imu samples */
void imu_samples(InterfaceIO *IO, const char* arguments);

/* algo_out */
void algo_out(InterfaceIO *IO, const char* arguments);

/* Handle UART Settings */
void uart_settings(InterfaceIO *Io, const char*);

/* -- Global Variables -- */

const static CliStruct_t Command_Handlers[] = {
    { .command = "list",           .handler = list_commands,  .description = "List all commands" },
	{ .command = "display_time",   .handler = display_time,   .description = "Display time and Date" },
    { .command = "uart",           .handler = uart_settings,  .description = "Do uart settings from here" },
    { .command = "cpu_monitor",    .handler = cpu_monitor,    .description = "Prints CPU Stats" },
	{ .command = "wifi" , 		   .handler = wifi_handler,	  .description = "Handler wifi settings" },
	{ .command = "mqtt" , 		   .handler = mqtt_handler,	  .description = "Handler mqtt settings" },
    { .command = "update",         .handler = NULL,           .description = "Should Put Device in update mode" },
	{ .command = "clear",          .handler = clear_screen,   .description = "clears screen" },
	{ .command = "imu_samples",    .handler = imu_samples,    .description = "prints the latest IMU samples" },
	{ .command = "algo_out",       .handler = algo_out,       .description = "prints the latest output of algorithm"},
};

static const char* CPU_USAGE_Commands[] = { "once", "continue" };

namespace WiFi
{
	void list(InterfaceIO *Io, const char*);

	void add_wifi(InterfaceIO *Io, const char*)
	{
	    char ssid[30] = {0};
	    char password[30] = {0};

	    const size_t ssid_len = Io->get_string_input(ssid, sizeof(ssid), "Enter SSID : ");
	    const size_t pwd_len  = Io->get_string_input(password, sizeof(password), "Enter Password : ");

	    IpcMessage msg;
	    msg.id = IpcID::WIFI_ADD;

	    // Format payload cleanly inside message
	    uint8_t *ptr = msg.payload;
	    *ptr++ = static_cast<uint8_t>(ssid_len);
	    memcpy(ptr, ssid, ssid_len);
	    ptr += ssid_len;

	    *ptr++ = static_cast<uint8_t>(pwd_len);
	    memcpy(ptr, password, pwd_len);

	    msg.length = static_cast<uint8_t>(ptr - msg.payload);

	    // Push to FreeRTOS Queue (Thread-safe, non-blocking if queue full)
	    if (xQueueSend(CliToIpcQueue, &msg, pdMS_TO_TICKS(100)) != pdPASS)
	    {
	        Io->print("Error: IPC Queue Full!\r\n");
	    }
	}

	void remove_wifi(InterfaceIO *Io, const char*)
	{
		Io->print("Enter SSID : ");
		char ssid[30] = {0};
		const size_t ssid_len = Io->get_string_input(ssid, sizeof(ssid));

		// send this data to the mdule to add to list
		// Queue format IPC ID, ssid buffer len, ssid, passowrd buffer len, password
		const size_t totalSize = 1 + 1 + ssid_len ;
		char *sending_temp_buffer = new char[totalSize];
		char *tempbuf = nullptr;

		if(sending_temp_buffer == nullptr)
		{
			Io->print("Couldn't get the heap buffer");
			return;
		}

		tempbuf = sending_temp_buffer;

		*tempbuf = IpcID::WIFI_REMOVE;
		tempbuf++;

		*tempbuf = totalSize;
		tempbuf++;

		*tempbuf = ssid_len;
		tempbuf++;

		strncpy(tempbuf, ssid, ssid_len);

		// send to queue
		xQueueSend(CliToIpcQueue, sending_temp_buffer, 100);
		delete[] sending_temp_buffer;
	}

	const static CliStruct_t wifiSubCommands[] =
	{
		{.command = "list", 		.handler = list, 		.description = "List wifi routers or commands"},
		{.command = "add_wifi", 	.handler = add_wifi, 	.description = "add new wifi with password"},
		{.command = "remove_wifi", 	.handler = remove_wifi, .description = "remove a wifi credential"},
	};

	constexpr uint8_t TotalCommands = sizeof(wifiSubCommands)/sizeof(wifiSubCommands[0]);

	void list(InterfaceIO *Io, const char*)
	{
	    for (uint8_t iter = 0; iter < TOTAL_COMMANDS ; ++iter)
	    {
	    	Io->printf("%d. %-10s: %s %s\r\n",
	    			iter + 1,
					Command_Handlers[iter].command,
					Command_Handlers[iter].description,
					Command_Handlers[iter].handler == NULL ? "(Not Implemented)" : "");
	    }
	}
}

/* -------------------------------------------------------------------------- */
/*                          Static Inline Function Group                      */
/* -------------------------------------------------------------------------- */


/* -- List All Registered Commands -- */
/* Iterates through `Command_Handlers` and prints each command name and description. */

static inline void list_commands(InterfaceIO *Io, const char*)
{
    for (uint8_t iter = 0; iter < TOTAL_COMMANDS ; ++iter)
    {
        Io->printf("%d. %-10s: %s %s\r\n",
			   iter + 1,
			   Command_Handlers[iter].command,
			   Command_Handlers[iter].description,
			   Command_Handlers[iter].handler == NULL ? "(Not Implemented)" : "");
    }
}

static inline void display_time(InterfaceIO *Io, const char* arg)
{
	if(arg == nullptr)
	{
		return;
	}

	char received_char = 0;
	char Buffer[120] = {0};

	do
	{
		read_time(Buffer, sizeof(Buffer));
		Io->print(Buffer);
		if(*arg == 'c')
		{
			if (Io->receive((uint8_t&)received_char, pdMS_TO_TICKS(500)))
			{
				if (received_char == ENTER || received_char == CAR_RET)
				{
					break;
				}
			}
		}
	}while(*arg == 'c');
}

/* -------------------------------------------------------------------------- */
/*                              CLI Logic Functions                           */
/* -------------------------------------------------------------------------- */

/* -- CLI Task -- */
/* FreeRTOS task that waits for a full command via UART interrupts and then dispatches it to the command handler. */
void cli_task(void *Arguments)
{
    // The safe, modern C++ way to cast down from a void pointer
    InterfaceIO *Obj = static_cast<InterfaceIO *>(Arguments);
    // Quick defensive check to ensure you didn't pass a null pointer
    if (Obj == nullptr) {
        vTaskDelete(NULL);
    }

    CmdLineInterface cli(Command_Handlers, TOTAL_COMMANDS, Obj);

    cli.command_handler();
}

/* -- Extract Number from String -- */
/* Scans `src_string` for the first digit sequence, converts it to a long, and returns it.
 * Sets `length` to number of chars consumed. */
long extract_number_from_string(const char *src_string, size_t *length)
{
    long number = __LONG_MAX__;
    const char *follower = src_string;
    char *endpointer = NULL;

    while (*follower != 0)
    {
        follower++;
        if (isdigit((int)*follower))
        {
            number = strtol(follower, &endpointer, 10);
            *length = endpointer - src_string;
            break;
        }
    }

    return number;
}


/* -- CPU Monitor Command -- */
/* Retrieves runtime stats for each FreeRTOS task and prints CPU usage and free stack.
 * If "continue" is passed, updates in place until ENTER is pressed. */
void cpu_monitor(InterfaceIO *IO, const char* arguments)
{
    uint8_t command_type = 0;
    if (arguments == NULL)
    {
    	IO->print("Please pass arguments\r\n");
        return;
    }

    uint8_t index = 0;

    while(arguments[index] == ' ')
    {
        index++;
    }

    if (strcasecmp(CPU_USAGE_Commands[0], arguments + index) == 0)
    {
        command_type = 1;  // once
    }
    else if (strcasecmp(CPU_USAGE_Commands[1], arguments + index) == 0)
    {
    	IO->print("Press Enter to stop\r\n");
        command_type = 2;  // continue
    }
    else
    {
    	IO->print("Invalid argument. Use \"once\" or \"continue\"\r\n");
        return;
    }

    uint32_t total_run_time = 0;
    uint8_t  total_tasks = 0;
    BaseType_t TaskIter = 0;

    char received_char = 0;
    TaskStatus_t task_status[TOTAL_TASKS_TO_WATCH] = { 0 };

    IO->printf("%-10s | %-6s | %-17s |\r\n", "Task", "CPU%", "Free Stack (words)");
    IO->print("------------------------------------------------------\r\n");

    if (command_type == 2) // continuous
    {
    	IO->print("\033[?25l"); // Hide cursor
    }

    // Fixed refresh rate control (e.g., update every 500 ms)
	const TickType_t xRefreshPeriod = pdMS_TO_TICKS(500);
	TickType_t xLastWakeTime = xTaskGetTickCount();

	do
	{
		TickType_t xCurrentTime = xTaskGetTickCount();

		// ONLY calculate and print if the 500ms refresh period has elapsed
		if ((xCurrentTime - xLastWakeTime) >= xRefreshPeriod)
		{
			xLastWakeTime = xCurrentTime;

			total_tasks = uxTaskGetSystemState(task_status, TOTAL_TASKS_TO_WATCH, &total_run_time);

			for (TaskIter = 0; TaskIter < total_tasks; ++TaskIter)
			{
				if (total_run_time > 0)
				{
					const float cpu_percentage = (task_status[TaskIter].ulRunTimeCounter * 100.0f) / total_run_time;
					IO->printf("%-10s | %6.2f%% | %18d |\r\n",
									task_status[TaskIter].pcTaskName,
									cpu_percentage,
									task_status[TaskIter].usStackHighWaterMark);
				}
				else
				{
					IO->printf("%-10s | --.--%% | %18d |\r\n",
									task_status[TaskIter].pcTaskName,
									task_status[TaskIter].usStackHighWaterMark);
				}
			}

			if (command_type == 2) // continuous
			{
				// Move cursor up exactly by the number of tasks printed to prepare for overwrite
				IO->printf("\033[%dA", total_tasks);
			}
		}

		// Continuous Mode: Poll for exit key with a small, CPU-friendly sleep window
		if (command_type == 2)
		{
			// Blocks the task completely for 20ms waiting for input, letting the CPU rest.
			// 20ms gives instant UI responsiveness while dropping CPU utilization close to 0%.
			if (IO->receive((uint8_t&)received_char, pdMS_TO_TICKS(20)))
			{
				if (received_char == ENTER || received_char == CAR_RET)
				{
					break;
				}
			}
		}

	} while (command_type == 2);

	if (command_type == 2) // continuous
	{
		// Clean up the terminal space: move past the table block and restore cursor
		IO->printf("\033[%dB", total_tasks);
		IO->print("\033[?25h\r\n");
	}
}

void wifi_handler(InterfaceIO *IO, const char* arguments)
{
	using namespace WiFi;

	for(uint8_t Iter = 0; Iter < TotalCommands; ++Iter)
	{
		const size_t CmdLen = strlen(wifiSubCommands[Iter].command);

		if (strncasecmp(wifiSubCommands[Iter].command, arguments + 1, CmdLen) == 0)
		{
			IO->print("Got command \r\n");
			if (wifiSubCommands[Iter].handler != NULL)
			{
				const char *Arguments =
						(arguments[CmdLen] == NULL_CHAR) ?
								NULL : strchr(arguments, ' ');
				wifiSubCommands[Iter].handler(IO, Arguments);
			}
			else
			{
				IO->print("Not handled\r\n");
			}
			break;
		}
	}
}

void mqtt_cmd_handler(InterfaceIO *IO, const char* arguments)
{

}
void mqtt_handler(InterfaceIO *IO, const char* arguments)
{

}

void clear_screen(InterfaceIO *IO, const char* arguments)
{
    (void)arguments;

    if (IO != nullptr)
    {
        // \033[2J  -> Clears the entire screen
        // \033[H   -> Moves the cursor to the home position (top-left corner)
        IO->print("\033[2J\033[H");
    }
}

namespace
{
	template <size_t N>
	constexpr size_t str_len(const char (&)[N]) noexcept
	{
		return (N > 0U) ? (N - 1U) : 0U;
	}

	imu_sampling_modes parse_sampling_mode(const char *args) noexcept
	{
		if (args == nullptr || args[0] == '\0')
		{
			return imu_sampling_modes::current;
		}

		constexpr char avg_cmd[]     = "avg";
		constexpr char average_cmd[] = "average";
		constexpr char hz20_cmd[]    = "20Hz";

		if (strncasecmp(args, avg_cmd, str_len(avg_cmd)) == 0 ||
				strncasecmp(args, average_cmd, str_len(average_cmd)) == 0)
		{
			return imu_sampling_modes::average;
		}

		if (strncasecmp(args, hz20_cmd, str_len(hz20_cmd)) == 0)
		{
			return imu_sampling_modes::sample_avg_20Hz;
		}

		return imu_sampling_modes::current;
	}
} // namespace

void imu_samples(InterfaceIO *IO, const char *arguments)
{
	if (IO == nullptr)
	{
		return;
	}

	if(cliPrintSampleQ == nullptr)
	{
		IO->print("QUEUE NOT INITIALIZED\r\n");
		return;
	}

	constexpr char help_cmd[] = "help";
	if (arguments != nullptr && strncasecmp(arguments, help_cmd, str_len(help_cmd)) == 0)
	{
		IO->print("Usage: imu_samples [current|avg|20Hz|help] (press Enter to stop)\r\n");
		return;
	}

	IO->printf("Got argument - [%s]\r\n", arguments);

	const imu_sampling_modes mode = parse_sampling_mode(arguments + 1);
	xQueueReset(cliPrintSampleQ);
	printSamples.store(mode, std::memory_order_release);

	float samples[3 * 2] = {0.0f};
	uint8_t received_char = 0U;
	uint32_t last_no_data_log_ms = HAL_GetTick();

	for (;;)
	{
		if (xQueueReceive(cliPrintSampleQ, samples, pdMS_TO_TICKS(100)) == pdPASS)
		{
			last_no_data_log_ms = HAL_GetTick();
			IO->printf(
					"ACC - %.3f, %.3f, %.3f | GYRO - %.3f, %.3f, %.3f\r\n",
					samples[0], samples[1], samples[2],
					samples[3], samples[4], samples[5]);
		}
		else if ((HAL_GetTick() - last_no_data_log_ms) >= 500U)
		{
			last_no_data_log_ms = HAL_GetTick();
			IO->print("NO DATA IN QUEUE\r\n");
		}

		if (IO->receive(received_char, pdMS_TO_TICKS(10)) == 1)
		{
			if (received_char == ENTER || received_char == CAR_RET)
			{
				break;
			}
		}
	}

	printSamples.store(imu_sampling_modes::none, std::memory_order_release);
	xQueueReset(cliPrintSampleQ);
}

namespace {

bool equals_ignore_case(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
    {
        return false;
    }

    while (*a != '\0' && *b != '\0')
    {
        unsigned char ca = static_cast<unsigned char>(*a);
        unsigned char cb = static_cast<unsigned char>(*b);
        if (std::tolower(ca) != std::tolower(cb))
        {
            return false;
        }
        ++a;
        ++b;
    }

    return (*a == '\0' && *b == '\0');
}

const char* skip_leading_spaces(const char* s)
{
    if (s == nullptr)
    {
        return "";
    }
    while (*s == ' ' || *s == '\t')
    {
        ++s;
    }
    return s;
}

bool parse_algo_out(const char* arg, Algo_Out& out_mode)
{
    const char* p = skip_leading_spaces(arg);
    if (*p == '\0' || equals_ignore_case(p, "none"))
    {
        out_mode = Algo_Out::none;
        return true;
    }
    if (equals_ignore_case(p, "orientation"))
    {
        out_mode = Algo_Out::orientation;
        return true;
    }
    if (equals_ignore_case(p, "acceleration"))
    {
        out_mode = Algo_Out::acceleration;
        return true;
    }
    if (equals_ignore_case(p, "velocity"))
    {
        out_mode = Algo_Out::velocity;
        return true;
    }
    if (equals_ignore_case(p, "location"))
    {
        out_mode = Algo_Out::location;
        return true;
    }
    return false;
}

const char* algo_out_label(Algo_Out mode)
{
    switch (mode)
    {
        case Algo_Out::orientation:  return "orientation";
        case Algo_Out::acceleration: return "acceleration";
        case Algo_Out::velocity:     return "velocity";
        case Algo_Out::location:     return "location";
        case Algo_Out::none:
        default:                     return "none";
    }
}

} // namespace

void algo_out(InterfaceIO *IO, const char* arguments)
{
    if (IO == nullptr)
    {
        return;
    }

    if (cliAlgoQ == nullptr)
    {
        IO->print("QUEUE NOT INITIALIZED\r\n");
        return;
    }

    Algo_Out mode = Algo_Out::none;
    if (!parse_algo_out(arguments, mode))
    {
        IO->print("Usage: algo_out <none|orientation|acceleration|velocity|location>\r\n");
        return;
    }

    // Request/select which 3-axis output algo_task should publish to AlgoQ
    cliAlgoRequest.store(mode, std::memory_order_release);

    if (mode == Algo_Out::none)
    {
        IO->print("ALGO OUT: none\r\n");
        return;
    }

    // Drain any stale samples so you read a fresh sample for the requested mode
    float sample[NO_OF_AXIS] = {0.0f};
    uint8_t received_char = 0;

    for (;;)
	{
		if (xQueueReceive(cliAlgoQ, sample, pdMS_TO_TICKS(1000)) != pdPASS)
		{
			IO->print("ALGO OUT TIMEOUT\r\n");
			continue;
		}

		IO->printf("%s: %.3f, %.3f, %.3f\r\n",
				  algo_out_label(mode),
				  static_cast<double>(sample[0]),
				  static_cast<double>(sample[1]),
				  static_cast<double>(sample[2]));

		if (IO->receive(received_char, pdMS_TO_TICKS(10)) == 1)
		{
			if (received_char == ENTER || received_char == CAR_RET)
			{
				break;
			}
		}

	}

    printSamples.store(imu_sampling_modes::none, std::memory_order_release);
	xQueueReset(cliPrintSampleQ);
}

static inline uint8_t is_baudrate_valid(const uint32_t BaudRate)
{
    uint8_t valid = 0;

    switch(BaudRate)
    {
        case 1200:
        case 4800:
        case 9600:
        case 19200:
        case 115200:
        case 460800:
        case 920600:
            valid = 1;
            break;
        default:
        	break;
    }

    return valid;
}

void uart_settings(InterfaceIO *IO, const char* Arguments)
{
    if(NULL == Arguments)
    {
        IO->print("Please provide BaudRate\r\n");
        return;
    }
    char* endptr = NULL;

    uint32_t NewBaudRate = strtol(Arguments, &endptr, 10);

    if(0 == NewBaudRate || is_baudrate_valid(NewBaudRate) != 1)
    {
    	IO->print("Please provide Valid BaudRate\r\n");
        return;
    }

    Settings uart_settings = { .config_id = Config_t::UART_CONFIG};
    memcpy(&uart_settings.Buffer, &NewBaudRate, sizeof(NewBaudRate ));

//    xQueueSend(SettingsQueue, &uart_settings, portMAX_DELAY);
}

