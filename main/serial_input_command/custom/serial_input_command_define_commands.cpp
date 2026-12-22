/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Termostato diferencial' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"


#include <cstring>
#include <algorithm>
#include "esp_system.h"

#include "print_uart/print_uart.h"
#include "common_functions.h"
#include "../serial_input_command.h"
#include "./serial_input_command_define_commands.h"
#include "./serial_input_command_define_commands_functions.h"
#include "config_var/config_var.h"
#include "ntp/ntp.h"
#include "wifi/wifi.h"
#include "ota_update/ota_update.h"
#include "tasks/tasks.h"
#include "tasks/task_lazy_actions.h"
#include "VERSION.h"
#include "eprom/eprom.h"


static void message_cue_task()
{
	printUart("Enviado comando a la tarea de acciones");
}


bool SerialInputCommand::runInputCommand(std::string inputCompleted)
{
	std::string command;
	std::string argument;

	std::string inputCompletedUpper = inputCompleted;
	std::transform(inputCompletedUpper.begin(), inputCompletedUpper.end(), inputCompletedUpper.begin(), ::toupper);

	command = "VERSION";  // Comando literal
	if (inputCompletedUpper == command)
	{
		printUart("Version actual: %s", versionGetDisplay().c_str());
		return true;
	}

	command = "REBOOT";  // Comando literal
	if (inputCompletedUpper == command)
	{
		printUart("REINICIANDO");
		esp_restart();
		return true;
	}

	command = "MEMFREE";  // Comando literal
	if (inputCompletedUpper == command)
	{
		size_t freeHeap = esp_get_free_heap_size();
		printUart("Ram libre: %u (%u Kb)\n\r", freeHeap, freeHeap / 1024);
		return true;
	}

	command = "CONFIG LIST";  // Comando literal
	if (inputCompletedUpper == command)
	{
		ConfigVar::printList(false, "");
		return true;
	}

	command = "CONFIG LIST ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		argument = _getArgument(inputCompleted, command);
		ConfigVar::printList(false, argument);
		return true;
	}

	command = "CONFIG EXTENDLIST";  // Comando con literal
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		ConfigVar::printList(true, "");
		return true;
	}

	command = "CONFIG EXTENDLIST ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		argument = _getArgument(inputCompleted, command);
		ConfigVar::printList(true, argument);
		return true;
	}

	command = "CONFIG GETID ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		argument = _getArgument(inputCompleted, command);
		if (argument.empty() || isNumeric(argument) == false)
		{
			printUart("EEE ID no es un número válido");
			return false;
		}
		return printConfigById(argument);
	}

	command = "CONFIG GET ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		argument = _getArgument(inputCompleted, command, true);
		if (argument.empty()) return false;
		return printConfigByName(argument);
	}

	command = "CONFIG SETID ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		std::string configIdStr;
		std::string configValueStr;
		argument = _getArgument(inputCompleted, command, true);
		if (argument.empty())
		{
			printUart("EEE Falta argumento");
			return false;
		}
		if (!splitArgumentByNameAndValue(argument, configIdStr, configValueStr))
		{
			printUart("EEE Al obtener Nombre/Valor");
			return false;
		}
		if (!isNumeric(configIdStr))
		{
			printUart("EEE ID no es numérico: %s", configIdStr.c_str());
			return false;
		}
		const char* configName = ConfigVar::getNameById(std::stoi(configIdStr));
		if (configName == nullptr || strlen(configName) == 0)
		{
			printUart("EEE La variable no existe");
			return false;
		}
		return setConfigNameValue(configName, configValueStr);
	}

	command = "CONFIG SET ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		std::string configNameStr;
		std::string configValueStr;
		argument = _getArgument(inputCompleted, command, true);
		if (argument.empty()) return false;
		if (!splitArgumentByNameAndValue(argument, configNameStr, configValueStr))
		{
			printUart("EEE Al obtener Nombre/Valor");
			return false;
		}
		char* configName = (char*)configNameStr.c_str();
		setConfigNameValue(configName, configValueStr);
		return true;
	}

	command = "EPROM RELOAD";  // Comando literal
	if (inputCompletedUpper == command)
	{
		ConfigVar::loadFromEprom();
		return true;
	}

	command = "EPROM SAVE";  // Comando literal
	if (inputCompletedUpper == command)
	{
		#if CONFIG_COMPILE_WITH_NETWORK == 1
			// CFG_DATE: registrar la fecha/hora local de este guardado.
			ConfigVar::setValueByName("CFG_DATE", Ntp.getLocalTimeString());
		#endif
		ConfigVar::save();
		return true;
	}

	command = "EPROM CLEAR KEEP NETWORK";  // Comando literal
	if (inputCompletedUpper == command)
	{
		cue_lazy_action_config_clear_no_network("serial_input_command_define_commands.cpp");
		message_cue_task();
		return true;
	}

	command = "EPROM CLEAR";  // Comando literal
	if (inputCompletedUpper == command)
	{
		cue_lazy_action_config_clear("serial_input_command_define_commands.cpp");
		message_cue_task();
		return true;
	}

	command = "TEST TASKS";  // Comando literal
	if (inputCompletedUpper == command)
	{
		printTasks();
		return true;
	}

	#if CONFIG_COMPILE_WITH_NETWORK == 1

		command = "WIFI STATUS";  // Comando literal
		if (inputCompletedUpper == command)
		{
			Wifi.printInfo(true);
			return true;
		}

		command = "WIFI CONNECT";  // Comando literal
		if (inputCompletedUpper == command)
		{
			Wifi.connect();
			return true;
		}

		command = "WIFI DISCONNECT";  // Comando literal
		if (inputCompletedUpper == command)
		{
			Wifi.disconnect();
			return true;
		}

		command = "WIFI SCAN";  // Comando literal
		if (inputCompletedUpper == command)
		{
			Wifi.scan(true);
			return true;
		}

		command = "OTA UPDATE";  // Comando literal
		if (inputCompletedUpper == command)
		{
			cue_lazy_action_ota_update("serial_input_command_define_commands.cpp");
			return true;
		}

		command = "OTA VERSION";  // Comando literal
		if (inputCompletedUpper == command)
		{
			printUart("Versión OTA: %s", OtaUpdate::getVersion().c_str());
			return true;
		}

	#endif

	command = "TEST RELAYS";  // Comando literal
	if (inputCompletedUpper == command)
	{
		cue_lazy_action_test_relays("serial_input_command_define_commands.cpp");
		message_cue_task();
		return true;
	}
	
	command = "TEST LEDS";  // Comando literal
	if (inputCompletedUpper == command)
	{
		cue_lazy_action_test_leds("serial_input_command_define_commands.cpp");
		message_cue_task();
		return true;
	}
	
	command = "LOG GENERAL ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		argument = _getArgument(inputCompleted, command, true);
		setConfigLogLevel("CFG_LOG_LEVEL_ESP32", argument);
		return true;
	}

	command = "LOG NETWORK ";  // Comando con argumento
	if (inputCompletedUpper.rfind(command, 0) == 0)
	{
		argument = _getArgument(inputCompleted, command, true);
		setConfigLogLevel("CFG_LOG_LEVEL_NETWORK", argument);
		return true;
	}

	return false;

}