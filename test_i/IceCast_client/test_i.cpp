/***************************************************************************
*   Copyright (C) 2009 by Erik Sohns   *
*   erik.sohns@web.de   *
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
*   This program is distributed in the hope that it will be useful,       *
*   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
*   GNU General Public License for more details.                          *
*                                                                         *
*   You should have received a copy of the GNU General Public License     *
*   along with this program; if not, write to the                         *
*   Free Software Foundation, Inc.,                                       *
*   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
***************************************************************************/
#include "stdafx.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
// *NOTE*: uuids.h doesn't have double include protection
#if defined (UUIDS_H)
#else
#define UUIDS_H
#include "uuids.h"
#endif // UUIDS_H
#elif defined (ACE_LINUX)
#include "sys/capability.h"
#include "linux/capability.h"
#endif // ACE_WIN32 || ACE_WIN64

#include <iostream>
#include <limits>
#include <regex>
#include <string>

#include "ace/Configuration.h"
#include "ace/Configuration_Import_Export.h"
#include "ace/Get_Opt.h"
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "ace/Init_ACE.h"
#endif // ACE_WIN32 || ACE_WIN64
#include "ace/Log_Msg.h"
#include "ace/Profile_Timer.h"
#include "ace/Sig_Handler.h"
#include "ace/Signal.h"
#include "ace/Version.h"

#if defined (HAVE_CONFIG_H)
#include "Common_config.h"
#endif // HAVE_CONFIG_H

#include "common_os_tools.h"
#include "common_tools.h"

#include "common_error_tools.h"

#include "common_event_tools.h"

#include "common_logger_queue.h"
#include "common_log_tools.h"

#include "common_timer_tools.h"

#if defined (GTK_SUPPORT)
#include "common_ui_gtk_builder_definition.h"
#include "common_ui_gtk_defines.h"
#include "common_ui_gtk_manager_common.h"
#endif // GTK_SUPPORT

#if defined (HAVE_CONFIG_H)
#include "ACEStream_config.h"
#endif // HAVE_CONFIG_H

#include "stream_allocatorheap.h"

#if defined (LIBPIPEWIRE_SUPPORT)
#include "stream_lib_pipewire_common.h"
#endif // LIBPIPEWIRE_SUPPORT

#include "stream_misc_defines.h"

#include "stream_file_sink.h"

#if defined (HAVE_CONFIG_H)
#include "ACENetwork_config.h"
#endif // HAVE_CONFIG_H

#include "net_common_tools.h"
#include "net_defines.h"
#include "net_macros.h"

#include "net_client_defines.h"

#include "http_defines.h"

#if defined (GTK_SUPPORT)
#include "test_i_gtk_callbacks.h"
#endif // GTK_SUPPORT
#include "test_i_common.h"
#include "test_i_common_modules.h"
#include "test_i_connection_common.h"
#include "test_i_connection_manager_common.h"
#include "test_i_connection_stream.h"
#include "test_i_defines.h"
#include "test_i_eventhandler.h"
#include "test_i_message.h"
#include "test_i_session_message.h"
#include "test_i_signalhandler.h"

#include "test_i_icecast_client_common.h"
#include "test_i_icecast_client_defines.h"

const char stream_name_string_[] = ACE_TEXT_ALWAYS_CHAR ("M3UParserStream");
const char stream_name_string_2[] = ACE_TEXT_ALWAYS_CHAR ("AVStream");
const char stream_name_string_3[] = ACE_TEXT_ALWAYS_CHAR ("HTMLParserStream");

#if defined (PROJECTM_SUPPORT)
void
acestream_projectm_log_cb (const char* message_in,
                           projectm_log_level logLevel_in,
                           void* userData_in)
{
  // sanity check(s)
  ACE_ASSERT (message_in);

  enum ACE_Log_Priority log_priority_e = LM_INFO;
  switch (logLevel_in)
  {
    case PROJECTM_LOG_LEVEL_NOTSET:
      break;
    case PROJECTM_LOG_LEVEL_TRACE:
      log_priority_e = LM_TRACE;
      break;
    case PROJECTM_LOG_LEVEL_DEBUG:
      log_priority_e = LM_DEBUG;
      break;
    case PROJECTM_LOG_LEVEL_INFO:
      break;
    case PROJECTM_LOG_LEVEL_WARN:
      log_priority_e = LM_WARNING;
      break;
    case PROJECTM_LOG_LEVEL_ERROR:
      log_priority_e = LM_ERROR;
      break;
    case PROJECTM_LOG_LEVEL_FATAL:
      log_priority_e = LM_CRITICAL;
      break;
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("projectM: invalid/unknown log level (was: %d), returning\n"),
                  logLevel_in));
      return;
    }
  } // end SWITCH
  ACE_DEBUG ((log_priority_e,
              ACE_TEXT ("projectM: %s\n"),
              ACE_TEXT (message_in)));
}
#endif // PROJECTM_SUPPORT

void
do_print_usage (const std::string& programName_in)
{
  NETWORK_TRACE (ACE_TEXT ("::do_print_usage"));

  // enable verbatim boolean output
  std::cout.setf (std::ios::boolalpha);

  std::string configuration_path =
    Common_File_Tools::getConfigurationDataDirectory (ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_NAME),
                                                      ACE_TEXT_ALWAYS_CHAR (COMMON_LOCATION_TEST_I_SUBDIRECTORY),
                                                      true); // configuration-

  std::cout << ACE_TEXT_ALWAYS_CHAR ("usage: ")
            << programName_in
            << ACE_TEXT_ALWAYS_CHAR (" [OPTIONS]")
            << std::endl
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("currently available options:")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-d        : debug parser [")
            << COMMON_PARSER_DEFAULT_YACC_TRACE
            << ACE_TEXT_ALWAYS_CHAR ("])")
            << std::endl;
  std::string gtk_rc_file = configuration_path;
  gtk_rc_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  gtk_rc_file += ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_RC_FILE);
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-e [PATH] : Gtk .rc file [\"")
            << gtk_rc_file
            << ACE_TEXT_ALWAYS_CHAR ("\"]")
            << std::endl;
  std::string output_file = Common_File_Tools::getTempDirectory ();
  output_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  output_file +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_DEFAULT_OUTPUT_FILE);
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-f[[PATH]]: (output) file name [")
            << output_file
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
  std::string UI_file = configuration_path;
  UI_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  UI_file += ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_GLADE_FILE);
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-g[[PATH]]: UI definition file [\"")
            << UI_file
            << ACE_TEXT_ALWAYS_CHAR ("\"] {\"\": no GUI}")
            << std::endl;
  std::string ini_file = configuration_path;
  ini_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  ini_file += ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_FILE);
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-i [PATH] : configuration file [\"")
            << ini_file
            << ACE_TEXT_ALWAYS_CHAR ("\"]")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-l        : log to a file [")
            << false
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-r        : use reactor [")
            << (COMMON_EVENT_DEFAULT_DISPATCH == COMMON_EVENT_DISPATCH_REACTOR)
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-s [VALUE]: statistic reporting interval (second(s)) [")
            << STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S
            << ACE_TEXT_ALWAYS_CHAR ("] [0: off]")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-t        : trace information [")
            << false
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-u [URL]  : URL [")
            << ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_DEFAULT_URL)
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-v        : print version information and exit [")
            << false
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-w        : use pipewire [")
            << false
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
#endif // ACE_WIN32 || ACE_WIN64
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-z        : use hardware codecs [")
            << false
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
}

bool
do_process_arguments (int argc_in,
                      ACE_TCHAR** argv_in, // cannot be const...
#if defined (ACE_WIN32) || defined (ACE_WIN64)
                      bool& showConsole_out,
#endif
                      bool& debugParser_out,
#if defined (GTK_USE)
                      std::string& GtkRcFileName_out,
#endif // GTK_USE
                      std::string& fileName_out,
                      std::string& UIDefinitonFileName_out,
                      std::string& configurationFile_out,
                      bool& logToFile_out,
                      unsigned short& port_out,
                      bool& useReactor_out,
                      ACE_Time_Value& statisticReportingInterval_out,
                      bool& traceInformation_out,
                      std::string& URL_out,
                      bool& printVersionAndExit_out,
                      bool& useHardwareCodecs_out,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
                      bool& usePipewire_out,
#endif // ACE_WIN32 || ACE_WIN64
                      std::string& hostName_out,
                      ACE_INET_Addr& remoteHost_out,
                      bool& useSSL_out)
{
  NETWORK_TRACE (ACE_TEXT ("::do_process_arguments"));

  std::string configuration_path =
    Common_File_Tools::getConfigurationDataDirectory (ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_NAME),
                                                      ACE_TEXT_ALWAYS_CHAR (COMMON_LOCATION_TEST_I_SUBDIRECTORY),
                                                      true); // configuration-

  std::string temp_directory = Common_File_Tools::getTempDirectory ();

  // initialize results
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  showConsole_out = false;
#endif
  debugParser_out = COMMON_PARSER_DEFAULT_YACC_TRACE;
#if defined (GTK_USE)
  GtkRcFileName_out = configuration_path;
  GtkRcFileName_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  GtkRcFileName_out += ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_RC_FILE);
#endif // GTK_USE
  fileName_out = temp_directory;
  fileName_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  fileName_out +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_DEFAULT_OUTPUT_FILE);
  UIDefinitonFileName_out = configuration_path;
  UIDefinitonFileName_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  UIDefinitonFileName_out +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_GLADE_FILE);
  configurationFile_out = configuration_path;
  configurationFile_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  configurationFile_out +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_FILE);
  logToFile_out = false;
  port_out = 0;
  useReactor_out = (COMMON_EVENT_DEFAULT_DISPATCH == COMMON_EVENT_DISPATCH_REACTOR);
  statisticReportingInterval_out =
    (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S ? ACE_Time_Value (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S, 0)
                                                   : ACE_Time_Value::zero);
  traceInformation_out = false;
  URL_out = ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_DEFAULT_URL);
  printVersionAndExit_out = false;
  useHardwareCodecs_out = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  usePipewire_out = false;
#endif // ACE_WIN32 || ACE_WIN64
  hostName_out.clear ();
  int result =
    remoteHost_out.set (static_cast<u_short> (HTTP_DEFAULT_SERVER_PORT),
                        static_cast<ACE_UINT32> (INADDR_LOOPBACK),
                        1,
                        0);
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_INET_Addr::set (): \"%m\", aborting\n")));
    return false;
  } // end IF
  useSSL_out = false;

  ACE_Get_Opt argument_parser (argc_in,
                               argv_in,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
                               ACE_TEXT ("cde:f:g:i:lrs:tu:vz"),
#else
                               ACE_TEXT ("de:f:g:i:lrs:tu:vwz"),
#endif // ACE_WIN32 || ACE_WIN64
                               1,                         // skip command name
                               1,                         // report parsing errors
                               ACE_Get_Opt::PERMUTE_ARGS, // ordering
                               0);                        // for now, don't use long options

  int option = 0;
  std::stringstream converter;
  while ((option = argument_parser ()) != EOF)
  {
    switch (option)
    {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      case 'c':
      {
        showConsole_out = true;
        break;
      }
#endif // ACE_WIN32 || ACE_WIN64
      case 'd':
      {
        debugParser_out = true;
        break;
      }
      case 'e':
      {
#if defined (GTK_USE)
        GtkRcFileName_out = ACE_TEXT_ALWAYS_CHAR (argument_parser.opt_arg ());
#endif // GTK_USE
        break;
      }
      case 'f':
      {
        fileName_out = ACE_TEXT_ALWAYS_CHAR (argument_parser.opt_arg ());
        break;
      }
      case 'g':
      {
        UIDefinitonFileName_out =
          ACE_TEXT_ALWAYS_CHAR (argument_parser.opt_arg ());
        break;
      }
      case 'i':
      {
        configurationFile_out =
          ACE_TEXT_ALWAYS_CHAR (argument_parser.opt_arg ());
        break;
      }
      case 'l':
      {
        logToFile_out = true;
        break;
      }
      case 'r':
      {
        useReactor_out = true;
        break;
      }
      case 's':
      {
        unsigned int value = 0;
        converter.clear ();
        converter.str (ACE_TEXT_ALWAYS_CHAR (""));
        converter << ACE_TEXT_ALWAYS_CHAR (argument_parser.opt_arg ());
        converter >> value;
        statisticReportingInterval_out =
          (value ? ACE_Time_Value (value, 0) : ACE_Time_Value::zero);
        break;
      }
      case 't':
      {
        traceInformation_out = true;
        break;
      }
      case 'u':
      {
        URL_out = ACE_TEXT_ALWAYS_CHAR (argument_parser.opt_arg ());

        // step1: parse URL
        std::string URI_s;
        if (!HTTP_Tools::parseURL (URL_out,
                                   remoteHost_out,
                                   hostName_out,
                                   URI_s,
                                   useSSL_out))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to HTTP_Tools::parseURL(\"%s\"), aborting\n"),
                      ACE_TEXT (URL_out.c_str ())));
          return false;
        } // end IF

//        std::string hostname_string = hostName_out;
//        size_t position =
//          hostname_string.find_last_of (':', std::string::npos);
//        if (position == std::string::npos)
//        {
//          port_out = (useSSL_out ? HTTPS_DEFAULT_SERVER_PORT
//                                 : HTTP_DEFAULT_SERVER_PORT);
//          hostname_string += ':';
//          std::ostringstream converter;
//          converter << port_out;
//          hostname_string += converter.str ();
//        } // end IF
//        else
//        {
//          std::istringstream converter (hostname_string.substr (position + 1,
//                                                                std::string::npos));
//          converter >> port_out;
//        } // end ELSE
//        result = remoteHost_out.set (hostname_string.c_str (),
//                                     AF_INET);
//        if (result == -1)
//        {
//          ACE_DEBUG ((LM_ERROR,
//                      ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", aborting\n"),
//                      ACE_TEXT (hostname_string.c_str ())));
//          return false;
//        } // end IF

        // step2: validate address/verify host name exists
        //        --> resolve
        char buffer_a[HOST_NAME_MAX];
        ACE_OS::memset (buffer_a, 0, sizeof (char[HOST_NAME_MAX]));
        result = remoteHost_out.get_host_name (buffer_a,
                                               sizeof (char[HOST_NAME_MAX]));
        if (result == -1)
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to ACE_INET_Addr::get_host_name(): \"%m\", aborting\n")));
          return false;
        } // end IF
        std::string hostname = buffer_a;
        std::string dotted_decimal_string;
        if (!Net_Common_Tools::getAddress (hostname,
                                           dotted_decimal_string))
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("failed to Net_Common_Tools::getAddress(\"%s\"), aborting\n"),
                      ACE_TEXT (hostname.c_str ())));
          return false;
        } // end IF

        break;
      }
      case 'v':
      {
        printVersionAndExit_out = true;
        break;
      }
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
      case 'w':
      {
        usePipewire_out = true;
        break;
      }
#endif // ACE_WIN32 || ACE_WIN64
      case 'z':
      {
        useHardwareCodecs_out = true;
        break;
      }
      // error handling
      case ':':
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("option \"%c\" requires an argument, aborting\n"),
                    argument_parser.opt_opt ()));
        return false;
      }
      case '?':
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("unrecognized option \"%s\", aborting\n"),
                    ACE_TEXT (argument_parser.last_option ())));
        return false;
      }
      case 0:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("found long option \"%s\", aborting\n"),
                    ACE_TEXT (argument_parser.long_option ())));
        return false;
      }
      default:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("parse error, aborting\n")));
        return false;
      }
    } // end SWITCH
  } // end WHILE

  return true;
}

void
do_initialize_signals (bool allowUserRuntimeConnect_in,
                       ACE_Sig_Set& signals_out,
                       ACE_Sig_Set& ignoredSignals_out)
{
  NETWORK_TRACE (ACE_TEXT ("::do_initialize_signals"));

  int result = -1;

  // initialize return value(s)
  result = signals_out.empty_set ();
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Sig_Set::empty_set(): \"%m\", returning\n")));
    return;
  } // end IF
  result = ignoredSignals_out.empty_set ();
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Sig_Set::empty_set(): \"%m\", returning\n")));
    return;
  } // end IF

  // *PORTABILITY*: on Windows(TM) platforms most signals are not defined, and
  //                ACE_Sig_Set::fill_set() doesn't really work as specified
  // --> add valid signals (see <signal.h>)...
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  signals_out.sig_add (SIGINT);            // 2       /* interrupt */
  signals_out.sig_add (SIGILL);            // 4       /* illegal instruction - invalid function image */
  signals_out.sig_add (SIGFPE);            // 8       /* floating point exception */
  //  signals_out.sig_add (SIGSEGV);           // 11      /* segment violation */
  signals_out.sig_add (SIGTERM);           // 15      /* Software termination signal from kill */
  if (allowUserRuntimeConnect_in)
  {
    signals_out.sig_add (SIGBREAK);        // 21      /* Ctrl-Break sequence */
    ignoredSignals_out.sig_add (SIGBREAK); // 21      /* Ctrl-Break sequence */
  } // end IF
  signals_out.sig_add (SIGABRT);           // 22      /* abnormal termination triggered by abort call */
  signals_out.sig_add (SIGABRT_COMPAT);    // 6       /* SIGABRT compatible with other platforms, same as SIGABRT */
#else
  result = signals_out.fill_set ();
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Sig_Set::fill_set(): \"%m\", returning\n")));
    return;
  } // end IF
  // *NOTE*: cannot handle some signals --> registration fails for these...
  signals_out.sig_del (SIGKILL);           // 9       /* Kill signal */
  signals_out.sig_del (SIGSTOP);           // 19      /* Stop process */
  // ---------------------------------------------------------------------------
  if (!allowUserRuntimeConnect_in)
  {
    signals_out.sig_del (SIGUSR1);         // 10      /* User-defined signal 1 */
    ignoredSignals_out.sig_add (SIGUSR1);  // 10      /* User-defined signal 1 */
  } // end IF
  // *NOTE* core dump on SIGSEGV
  signals_out.sig_del (SIGSEGV);           // 11      /* Segmentation fault: Invalid memory reference */
  // *NOTE* don't care about SIGPIPE
  signals_out.sig_del (SIGPIPE);           // 12      /* Broken pipe: write to pipe with no readers */

#if defined (VALGRIND_USE)
  // *NOTE*: valgrind uses SIGRT32 (--> SIGRTMAX ?) and apparently will not work
  // if the application installs its own handler (see documentation)
  if (RUNNING_ON_VALGRIND)
    signals_out.sig_del (SIGRTMAX);        // 64
#endif // VALGRIND_USE
#endif // ACE_WIN32 || ACE_WIN64
}

bool
do_parse_configuration_file (const std::string& fileName_in,
                            Test_I_IceCastClient_ServerConfigurations_t& configuration_inout)
{
  NETWORK_TRACE (ACE_TEXT ("::do_parse_configuration_file"));

  // initialize return value(s)
  configuration_inout.clear ();

  ACE_Configuration_Heap configuration_heap;
  int result = configuration_heap.open ();
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("ACE_Configuration_Heap::open() failed: \"%m\", aborting\n")));
    return false;
  } // end IF

  ACE_Ini_ImpExp ini_import_export (configuration_heap);
  result = ini_import_export.import_config (fileName_in.c_str ());
  if (unlikely (result == -1))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("ACE_Ini_ImpExp::import_config(\"%s\") failed, aborting\n"),
                ACE_TEXT (fileName_in.c_str ())));
    return false;
  } // end IF

  // find/open "channels" section...
  ACE_Configuration_Section_Key root_section_key;
  result =
    configuration_heap.open_section (configuration_heap.root_section (),
                                     ACE_TEXT (TEST_I_ICECAST_CLIENT_INI_SERVERS_SECTION_HEADER),
                                     0, // MUST exist !
                                     root_section_key);
  if (unlikely (result == -1))
  {
    ACE_ERROR ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Configuration_Heap::open_section(%s), returning\n"),
                ACE_TEXT (TEST_I_ICECAST_CLIENT_INI_SERVERS_SECTION_HEADER)));
    return false;
  } // end IF

  // import servers...
  int index = 0;
  ACE_TString section_name;
  struct Test_I_IceCastClient_ServerConfiguration server_configuration_s;
  unsigned int server_number = 0;
  while (configuration_heap.enumerate_sections (root_section_key,
                                                index,
                                                section_name) == 0)
  {
    // open section
    ACE_Configuration_Section_Key section_key;
    result =
      configuration_heap.open_section (root_section_key,
                                       ACE_TEXT (section_name.c_str ()),
                                       0, // MUST exist !
                                       section_key);
    ACE_ASSERT (result == 0);

    int index_2 = 0;
    ACE_TString item_name, item_value;
    ACE_Configuration::VALUETYPE item_type;
    u_int item_value_2;
    while (configuration_heap.enumerate_values (section_key,
                                                index_2,
                                                item_name,
                                                item_type) == 0)
    {
      switch (item_type)
      {
        case ACE_Configuration::INTEGER:
        {
          result =
            configuration_heap.get_integer_value (section_key,
                                                  ACE_TEXT (item_name.c_str ()),
                                                  item_value_2);
          if (unlikely (result == -1))
          {
            ACE_ERROR ((LM_ERROR,
                        ACE_TEXT ("failed to ACE_Configuration_Heap::get_string_value(\"%s\"): \"%m\", aborting\n"),
                        ACE_TEXT (item_name.c_str ())));
            return false;
          } // end IF
          if (!ACE_OS::strcmp (item_name.c_str (),
                               ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_SERVER_NUMBER_KEY)))
            server_number = item_value_2;
          break;
        }
        case ACE_Configuration::STRING:
        {
          result =
              configuration_heap.get_string_value (section_key,
                                                   ACE_TEXT (item_name.c_str ()),
                                                   item_value);
          if (unlikely (result == -1))
          {
            ACE_ERROR ((LM_ERROR,
                       ACE_TEXT ("failed to ACE_Configuration_Heap::get_string_value(\"%s\"): \"%m\", aborting\n"),
                       ACE_TEXT (item_name.c_str ())));
            return false;
          } // end IF
          // *TODO*: this should be an integer ! (see above)
          if (!ACE_OS::strcmp (item_name.c_str (),
                               ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_SERVER_NUMBER_KEY)))
            server_number = ACE_OS::atoi (item_value.c_str ());
          else if (!ACE_OS::strcmp (item_name.c_str (),
                                    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_SERVER_NAME_KEY)))
            server_configuration_s.name = item_value.c_str ();
          else if (!ACE_OS::strcmp (item_name.c_str (),
                                    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_SERVER_URL_KEY)))
            server_configuration_s.URL = item_value.c_str ();
          break;
        }
        default:
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("invalid/unknown item type (was: %d), continuing\n"),
                      item_type));
          break;
        }
      } // end SWITCH
      ++index_2;
    } // end WHILE
    configuration_inout.insert (std::make_pair (server_number, server_configuration_s));
    server_configuration_s.clear ();
    ++index;
  } // end WHILE
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("imported \"%s\": %B server(s)\n"),
              ACE_TEXT (fileName_in.c_str ()),
              configuration_inout.size ()));

  return true;
}

void
do_work (bool debugParser_in,
         const std::string& configurationFile_in,
         const std::string& fileName_in,
         const std::string& UIDefinitionFileName_in,
         bool useReactor_in,
         const ACE_Time_Value& statisticReportingInterval_in,
         const std::string& URL_in,
         const ACE_INET_Addr& remoteHost_in,
         bool useHardwareCodecs_in,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
         bool usePipewire_in,
#endif // ACE_WIN32 || ACE_WIN64
         struct Test_I_IceCastClient_Configuration& configuration_in,
         struct Test_I_IceCastClient_UI_CBData& CBData_in,
         const ACE_Sig_Set& signalSet_in,
         const ACE_Sig_Set& ignoredSignalSet_in,
         Common_SignalActions_t& previousSignalActions_inout,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
         bool showConsole_in,
#endif // ACE_WIN32 || ACE_WIN64
         Test_I_SignalHandler& signalHandler_in)
{
  NETWORK_TRACE (ACE_TEXT ("::do_work"));

  // step0a: initialize configuration and stream
  Test_I_IceCastClient_ServerConfigurations_t servers_a;
  if (unlikely (!do_parse_configuration_file (configurationFile_in,
                                              servers_a)))
  {
    ACE_DEBUG ((LM_ERROR,
               ACE_TEXT ("failed to do_parse_configuration_file(\"%s\"), returning\n"),
               ACE_TEXT (configurationFile_in.c_str ())));
    return;
  } // end IF
  CBData_in.servers = &servers_a;

#if defined (SSL_SUPPORT)
  std::string filename_string =
    Common_File_Tools::getConfigurationDataDirectory (ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_NAME),
                                                      (Common_Error_Tools::inDebugSession () ? ACE_TEXT_ALWAYS_CHAR ("..") : ACE_TEXT_ALWAYS_CHAR ("")),
                                                      false); // data
  filename_string += ACE_DIRECTORY_SEPARATOR_CHAR;
  filename_string +=
    ACE_TEXT_ALWAYS_CHAR (NET_PROTOCOL_DEFAULT_SSL_TRUSTED_CAS_FILENAME_STRING);
  if (unlikely (!Net_Common_Tools::initializeSSLContext (ACE_TEXT_ALWAYS_CHAR (""),
                                                         ACE_TEXT_ALWAYS_CHAR (""),
                                                         filename_string, // trusted CAs
                                                         true,            // client
                                                         NULL)))          // default context
  {
    ACE_DEBUG ((LM_ERROR,
               ACE_TEXT ("failed to Net_Common_Tools::initializeSSLContext(), returning\n")));
    return;
  } // end IF
#endif // SSL_SUPPORT

  Test_I_EventHandler message_handler (&CBData_in);
  Test_I_Event_Handler_Module event_handler_module (NULL,
                                                    ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));
  Test_I_EventHandler_2 message_handler_2 (&CBData_in);
  Test_I_Event_Handler_2_Module event_handler_module_2 (NULL,
                                                        ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));
  Test_I_EventHandler_3 message_handler_3 (&CBData_in);
  Test_I_Event_Handler_3_Module event_handler_module_3 (NULL,
                                                        ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));

  struct Common_Parser_FlexAllocatorConfiguration allocator_configuration;
  allocator_configuration.defaultBufferSize =
    TEST_I_ICECAST_CLIENT_DEFAULT_BUFFER_SIZE;
  Stream_AllocatorHeap_T<ACE_MT_SYNCH,
                         struct Common_AllocatorConfiguration> heap_allocator;
  if (!heap_allocator.initialize (allocator_configuration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to initialize heap allocator, returning\n")));
    return;
  } // end IF
  Test_I_MessageAllocator_t message_allocator (NET_STREAM_MAX_MESSAGES, // maximum #buffers
                                               &heap_allocator,         // heap allocator handle
                                               true);                   // block ?
  Test_I_MessageAllocator_2_t message_allocator_2 (NET_STREAM_MAX_MESSAGES, // maximum #buffers
                                                   &heap_allocator,         // heap allocator handle
                                                   true);                   // block ?
  Test_I_MessageAllocator_3_t message_allocator_3 (NET_STREAM_MAX_MESSAGES, // maximum #buffers
                                                   &heap_allocator,         // heap allocator handle
                                                   true);                   // block ?

  Test_I_IceCastClient_MessageQueue_2_t encoder_video_queue (NET_STREAM_MAX_MESSAGES, // --> unlimited
                                                             NULL);

  // *********************** socket configuration data ************************
  Test_I_IceCastClient_ConnectionConfiguration_t connection_configuration;
  connection_configuration.socketConfiguration.address = remoteHost_in;
  connection_configuration.allocatorConfiguration = &allocator_configuration;
  connection_configuration.socketConfiguration.useLoopBackDevice =
    connection_configuration.socketConfiguration.address.is_loopback ();
//  connection_configuration.statisticReportingInterval =
//    statisticReportingInterval_in;
  connection_configuration.messageAllocator = &message_allocator;
  //connection_configuration.PDUSize = bufferSize_in;
  //connection_configuration.userData = &CBData_in.configuration->userData;
  connection_configuration.streamConfiguration =
    &configuration_in.streamConfiguration;

  configuration_in.connectionConfigurations.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (""),
                                                                    &connection_configuration));

  Test_I_IceCastClient_ConnectionConfiguration_2_t connection_configuration_2;
  connection_configuration_2.allocatorConfiguration = &allocator_configuration;
  connection_configuration_2.socketConfiguration.useLoopBackDevice = false;
//  connection_configuration_2.statisticReportingInterval =
//    statisticReportingInterval_in;
  connection_configuration_2.messageAllocator = &message_allocator_2;
  connection_configuration_2.streamConfiguration =
    &configuration_in.streamConfiguration_2;
  configuration_in.connectionConfigurations.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("2"),
                                                                    &connection_configuration_2));

  Test_I_IceCastClient_ConnectionConfiguration_3_t connection_configuration_3;
  connection_configuration_3.socketConfiguration.address = remoteHost_in;
  connection_configuration_3.allocatorConfiguration = &allocator_configuration;
  connection_configuration_3.socketConfiguration.useLoopBackDevice =
    connection_configuration_3.socketConfiguration.address.is_loopback ();
//  connection_configuration_3.statisticReportingInterval =
//    statisticReportingInterval_in;
  connection_configuration_3.messageAllocator = &message_allocator_3;
  //connection_configuration_3.PDUSize = bufferSize_in;
  //connection_configuration_3.userData = &CBData_in.configuration->userData;
  connection_configuration_3.streamConfiguration =
    &configuration_in.streamConfiguration_3;

  configuration_in.connectionConfigurations.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("3"),
                                                                    &connection_configuration_3));

  // ********************** stream configuration data **************************
  // ********************** parser configuration data **************************
  //configuration_in.parserConfiguration.notifyProgress = false;
  //configuration_in.parserConfiguration_2.notifyProgress = false;
  configuration_in.parserConfiguration_3.notifyProgress = true;
#if defined(_DEBUG)
  configuration_in.parserConfiguration.debugParser = debugParser_in;
  if (debugParser_in)
    configuration_in.parserConfiguration.debugScanner = true;
#endif // _DEBUG
  // ********************** module configuration data **************************
  struct Stream_ModuleConfiguration module_configuration;
  struct Test_I_IceCastClient_ModuleHandlerConfiguration modulehandler_configuration;
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2;
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_2; // LibAV_Filter_2
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_3; // Delay_2 (Video-)
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_4; // Resize (Video-)
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_4a; // Display (Video-)
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_5; // Encoder
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_6; // Convert (to NV12)
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_2 modulehandler_configuration_2_7; // Convert (to RGB32)
  struct Test_I_IceCastClient_ModuleHandlerConfiguration_3 modulehandler_configuration_3;
  struct Stream_Miscellaneous_DelayConfiguration delay_configuration;
  struct Stream_Miscellaneous_DelayConfiguration delay_configuration_2;

  struct Test_I_IceCastClient_StreamConfiguration stream_configuration;
  modulehandler_configuration.allocatorConfiguration =
    &allocator_configuration;
  modulehandler_configuration.closeAfterReception = true;
  modulehandler_configuration.concurrency =
    STREAM_HEADMODULECONCURRENCY_CONCURRENT;
  modulehandler_configuration.connectionConfigurations =
    &configuration_in.connectionConfigurations;
  modulehandler_configuration.defragmentMode = STREAM_DEFRAGMENT_CONDENSE;
  //modulehandler_configuration.connectionManager = connection_manager_p;
//  configuration_in.parserConfiguration.debugParser = true;
//  configuration_in.parserConfiguration.debugScanner = true;
  modulehandler_configuration.messageAllocator = &message_allocator;
  modulehandler_configuration.parserConfiguration =
    &configuration_in.parserConfiguration;
//  modulehandler_configuration.statisticReportingInterval =
//    statisticReportingInterval_in;
  modulehandler_configuration.subscriber = &message_handler;
  //modulehandler_configuration.targetFileName = fileName_in;
  modulehandler_configuration.URL = URL_in;
  modulehandler_configuration.waitForConnect = false;
  // ******************** (sub-)stream configuration data *********************
  //if (bufferSize_in)
  //  CBData_in.configuration->allocatorConfiguration.defaultBufferSize =
  //    bufferSize_in;
  stream_configuration.messageAllocator = &message_allocator;
  stream_configuration.module = &event_handler_module;
  stream_configuration.printFinalReport = true;
  configuration_in.streamConfiguration.initialize (module_configuration,
                                                   modulehandler_configuration,
                                                   stream_configuration);

#if defined (FFMPEG_SUPPORT)
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_s; // decoder
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_2; // encoder
  codec_configuration_s.codecId = AV_CODEC_ID_VP9;

  if (useHardwareCodecs_in)
  { // *TODO*: select most advanced device type(s)
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    codec_configuration_s.deviceType = AV_HWDEVICE_TYPE_D3D11VA;
    codec_configuration_2.deviceType = AV_HWDEVICE_TYPE_D3D11VA;
#else
    codec_configuration_s.deviceType = AV_HWDEVICE_TYPE_VAAPI;
    codec_configuration_2.deviceType = AV_HWDEVICE_TYPE_VAAPI;
#endif // ACE_WIN32 || ACE_WIN64
  } // end IF
  codec_configuration_2.codecId = AV_CODEC_ID_H264;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  codec_configuration_2.codecName = ACE_TEXT_ALWAYS_CHAR ("h264_mf");
#endif // ACE_WIN32 || ACE_WIN64
  codec_configuration_2.profile = AV_PROFILE_H264_MAIN;
#endif // FFMPEG_SUPPORT

  modulehandler_configuration_2.allocatorConfiguration =
    &allocator_configuration;
  modulehandler_configuration_2.closeAfterReception = true;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_2.codecConfiguration = &codec_configuration_s;
#endif // FFMPEG_SUPPORT
  modulehandler_configuration_2.computeThroughput = true;
  modulehandler_configuration_2.concurrency =
    STREAM_HEADMODULECONCURRENCY_CONCURRENT;
  modulehandler_configuration_2.connectionConfigurations =
    &configuration_in.connectionConfigurations;
  modulehandler_configuration_2.handleResize = false;
  modulehandler_configuration_2.parserConfiguration =
    &configuration_in.parserConfiguration;
//  modulehandler_configuration_2.statisticReportingInterval =
//    statisticReportingInterval_in;
  modulehandler_configuration_2.queue = &encoder_video_queue;
  modulehandler_configuration_2.subscriber = &message_handler_2;
  modulehandler_configuration_2.targetFileName = fileName_in;
  modulehandler_configuration_2.URL = URL_in;
  modulehandler_configuration_2.waitForConnect = false;

  modulehandler_configuration_2.delayConfiguration = &delay_configuration;

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct Stream_MediaFramework_Direct3D_Configuration direct3D_configuration_s;
  if (!Stream_MediaFramework_DirectDraw_Tools::initialize ())
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_MediaFramework_DirectDraw_Tools::initialize(), returning\n")));
    return;
  } // end IF
  modulehandler_configuration_2.direct3DConfiguration =
    &direct3D_configuration_s;

  struct tWAVEFORMATEX waveformatex_s;
  ACE_OS::memset (&waveformatex_s, 0, sizeof (struct tWAVEFORMATEX));
  waveformatex_s.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
  waveformatex_s.nChannels = 2;
  waveformatex_s.nSamplesPerSec = 48000;
  waveformatex_s.wBitsPerSample = 32;
  waveformatex_s.nBlockAlign =
    (waveformatex_s.nChannels * (waveformatex_s.wBitsPerSample / 8));
  waveformatex_s.nAvgBytesPerSec =
    (waveformatex_s.nSamplesPerSec * waveformatex_s.nBlockAlign);
  //waveformatex_s.cbSize = 0;
  struct _AMMediaType media_type_s;
  ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
  if (!Stream_MediaFramework_DirectShow_Tools::fromWaveFormatEx (waveformatex_s,
                                                                 media_type_s))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_MediaFramework_DirectShow_Tools::fromWaveFormatEx(), returning\n")));
    return;
  } // end IF
#else
  struct Stream_MediaFramework_ALSA_Configuration ALSA_configuration;
  modulehandler_configuration_2.ALSAConfiguration = &ALSA_configuration;

  struct Stream_MediaFramework_ALSA_MediaType media_type_s;
  media_type_s.channels = 2;
  media_type_s.format = SND_PCM_FORMAT_FLOAT;
  media_type_s.rate = 48000;
#endif // ACE_WIN32 || ACE_WIN64
#if defined (FFMPEG_SUPPORT)
  Stream_MediaFramework_MediaTypeConverter_T<struct Stream_MediaFramework_FFMPEG_MediaType> media_type_converter;
  media_type_converter.getMediaType (media_type_s,
                                     STREAM_MEDIATYPE_AUDIO,
                                     modulehandler_configuration_2.outputFormat.audio);
  modulehandler_configuration_2.outputFormat.video.format = AV_PIX_FMT_BGRA;
  modulehandler_configuration_2.outputFormat.video.resolution = { 1920, 1080 };
#else
  modulehandler_configuration_2.outputFormat = media_type_s;
#endif // FFMPEG_SUPPORT
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#endif // ACE_WIN32 || ACE_WIN64

#if defined (LIBPIPEWIRE_SUPPORT)
  struct Stream_MediaFramework_Pipewire_Configuration pipewire_configuration;
  modulehandler_configuration_2.pipewireConfiguration = &pipewire_configuration;
  CBData_in.pipewireConfiguration = &pipewire_configuration;
#endif // LIBPIPEWIRE_SUPPORT

#if defined (GTK_SUPPORT)
  struct Stream_Visualization_GTK_Cairo_SpectrumAnalyzer_Configuration spectrum_analyzer_configuration;
  modulehandler_configuration_2.spectrumAnalyzerConfiguration =
    &spectrum_analyzer_configuration;
#endif // GTK_SUPPORT

  struct Test_I_IceCastClient_StreamConfiguration_2 stream_configuration_2;
  stream_configuration_2.messageAllocator = &message_allocator_2;
  stream_configuration_2.module = &event_handler_module_2;
  stream_configuration_2.printFinalReport = true;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  stream_configuration_2.renderer = STREAM_DEVICE_RENDERER_WASAPI;
#else
  if (usePipewire_in)
    stream_configuration_2.renderer = STREAM_DEVICE_RENDERER_PIPEWIRE;
  else
    stream_configuration_2.renderer = STREAM_DEVICE_RENDERER_ALSA;
#endif // ACE_WIN32 || ACE_WIN64
  configuration_in.streamConfiguration_2.initialize (module_configuration,
                                                     modulehandler_configuration_2,
                                                     stream_configuration_2);

  modulehandler_configuration_3.allocatorConfiguration =
    &allocator_configuration;
  modulehandler_configuration_3.closeAfterReception = true;
  modulehandler_configuration_3.concurrency =
    STREAM_HEADMODULECONCURRENCY_CONCURRENT;
  modulehandler_configuration_3.connectionConfigurations =
    &configuration_in.connectionConfigurations;
  modulehandler_configuration_3.defragmentMode = STREAM_DEFRAGMENT_CONDENSE;
  modulehandler_configuration_3.messageAllocator = &message_allocator;
  modulehandler_configuration_3.parserConfiguration =
    &configuration_in.parserConfiguration_3;
//  modulehandler_configuration.statisticReportingInterval =
//    statisticReportingInterval_in;
  modulehandler_configuration_3.subscriber = &message_handler_3;
  //modulehandler_configuration_3.xPathNameSpaces.push_back (std::make_pair (ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_XPATH_QUERY_NAMESPACE_DESC_STRING),
  //                                                                         ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_XPATH_QUERY_NAMESPACE_STRING)));
  modulehandler_configuration_3.xPathQueryString =
    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_XPATH_QUERY_URL_STRING);
  //modulehandler_configuration.targetFileName = fileName_in;
  //modulehandler_configuration_3.URL = URL_in;
  modulehandler_configuration_3.waitForConnect = false;
  // ******************** (sub-)stream configuration data *********************
  //if (bufferSize_in)
  //  CBData_in.configuration->allocatorConfiguration.defaultBufferSize =
  //    bufferSize_in;
  struct Test_I_IceCastClient_StreamConfiguration_3 stream_configuration_3;
  stream_configuration_3.messageAllocator = &message_allocator_3;
  stream_configuration_3.module = &event_handler_module_3;
  stream_configuration_3.printFinalReport = true;
  configuration_in.streamConfiguration_3.initialize (module_configuration,
                                                     modulehandler_configuration_3,
                                                     stream_configuration_3);

#if defined (PROJECTM_SUPPORT)
  struct Stream_Visualization_ProjectM_Configuration projectm_configuration;
  std::string textures_path_string, presets_path_string;
#if defined (_DEBUG)
  projectm_set_log_callback (acestream_projectm_log_cb,
                              false,
                              NULL);
  projectm_set_log_level (PROJECTM_LOG_LEVEL_NOTSET,
                          false);
#endif // _DEBUG
  char* version_string_p = projectm_get_version_string ();
  ACE_DEBUG ((LM_INFO,
              ACE_TEXT ("using projectM version: %s\n"),
              ACE_TEXT (version_string_p)));
  projectm_free_string (version_string_p); version_string_p = NULL;

  modulehandler_configuration_2.projectMConfiguration =
    &projectm_configuration;

  modulehandler_configuration_2_2 = modulehandler_configuration_2;

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  ACE_OS::memset (&media_type_s, 0, sizeof (struct _AMMediaType));
  ACE_OS::memset (&waveformatex_s, 0, sizeof (struct tWAVEFORMATEX));
  waveformatex_s.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
  waveformatex_s.nChannels = 2;
  waveformatex_s.nSamplesPerSec = 44100;
  waveformatex_s.wBitsPerSample = 32;
  waveformatex_s.nBlockAlign =
    (waveformatex_s.nChannels * (waveformatex_s.wBitsPerSample / 8));
  waveformatex_s.nAvgBytesPerSec =
    (waveformatex_s.nSamplesPerSec * waveformatex_s.nBlockAlign);
  if (!Stream_MediaFramework_DirectShow_Tools::fromWaveFormatEx (waveformatex_s,
                                                                 media_type_s))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_MediaFramework_DirectShow_Tools::fromWaveFormatEx(), returning\n")));
    return;
  } // end IF
#else
  media_type_s.channels = 2;
  media_type_s.format = SND_PCM_FORMAT_FLOAT;
  media_type_s.rate = 44100;
#endif // ACE_WIN32 || ACE_WIN64
#if defined (FFMPEG_SUPPORT)
  media_type_converter.getMediaType (media_type_s,
                                     STREAM_MEDIATYPE_AUDIO,
                                     modulehandler_configuration_2_2.outputFormat.audio);
#else
  modulehandler_configuration_2_2.outputFormat = media_type_s;
#endif // FFMPEG_SUPPORT
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Stream_MediaFramework_DirectShow_Tools::free (media_type_s);
#endif // ACE_WIN32 || ACE_WIN64
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("LibAV_Filter_2"),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_2)));

  CBData_in.projectMConfiguration = &projectm_configuration;
#endif // PROJECTM_SUPPORT

  modulehandler_configuration_2_3 = modulehandler_configuration_2;

  delay_configuration_2.averageTokensPerInterval = 1;
  delay_configuration_2.catchUp = true;
  delay_configuration_2.interval =
    ACE_Time_Value (0, static_cast<suseconds_t> (1000000.0f / TEST_I_ICECAST_CLIENT_DEFAULT_INPUT_FRAMERATE)); // fps
  delay_configuration_2.mode =
    STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER;
  modulehandler_configuration_2_3.delayConfiguration = &delay_configuration_2;
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Delay_2"),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_3)));

  modulehandler_configuration_2_4 = modulehandler_configuration_2;
  modulehandler_configuration_2_4.handleResize = true;
  modulehandler_configuration_2_4.outputFormat.video.resolution =
    { STREAM_VIS_DEFAULT_WINDOW_WIDTH, STREAM_VIS_DEFAULT_WINDOW_HEIGHT };
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_4)));

  modulehandler_configuration_2_4a = modulehandler_configuration_2_4;
  modulehandler_configuration_2_4a.handleResize = true;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_DIRECT3D_DEFAULT_NAME_STRING),
#else
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_WAYLAND_WINDOW_DEFAULT_NAME_STRING),
#endif // ACE_WIN32 || ACE_WIN64
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_4a)));

  modulehandler_configuration_2_5 = modulehandler_configuration_2;
  modulehandler_configuration_2_5.codecConfiguration = &codec_configuration_2;
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_ENCODER_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_5)));
  modulehandler_configuration_2_6 = modulehandler_configuration_2;
  modulehandler_configuration_2_6.outputFormat.video.format = AV_PIX_FMT_NV12;
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_CONVERTER_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_6)));

  modulehandler_configuration_2_7 = modulehandler_configuration_2;
  modulehandler_configuration_2_7.outputFormat.video.format = AV_PIX_FMT_BGRA;
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("LibAV_Converter_2"),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2_7)));

  // step0c: initialize connection manager
  Test_I_ConnectionManager_t* connection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (connection_manager_p);
  connection_manager_p->initialize (std::numeric_limits<unsigned int>::max (),
                                    ACE_Time_Value (0, NET_STATISTIC_DEFAULT_VISIT_INTERVAL_MS * 1000));
  Test_I_ConnectionManager_2_t* connection_manager_2 =
    TEST_I_CONNECTIONMANAGER_SINGLETON_2::instance ();
  ACE_ASSERT (connection_manager_2);
  connection_manager_2->initialize (std::numeric_limits<unsigned int>::max (),
                                    ACE_Time_Value (0, NET_STATISTIC_DEFAULT_VISIT_INTERVAL_MS * 1000));
  Test_I_ConnectionManager_3_t* connection_manager_3 =
    TEST_I_CONNECTIONMANAGER_SINGLETON_3::instance ();
  ACE_ASSERT (connection_manager_3);
  connection_manager_3->initialize (std::numeric_limits<unsigned int>::max (),
                                    ACE_Time_Value (0, NET_STATISTIC_DEFAULT_VISIT_INTERVAL_MS * 1000));

#if defined (GTK_USE)
  Common_UI_GTK_Manager_t* gtk_manager_p = NULL;
#endif // GTK_USE
  struct Common_EventDispatchState event_dispatch_state_s;
  event_dispatch_state_s.configuration =
    &configuration_in.dispatchConfiguration;

  // step0b: initialize event dispatch
  configuration_in.dispatchConfiguration.numberOfReactorThreads =
    TEST_I_DEFAULT_NUMBER_OF_CLIENT_DISPATCH_THREADS;
  configuration_in.dispatchConfiguration.numberOfProactorThreads =
    TEST_I_DEFAULT_NUMBER_OF_CLIENT_DISPATCH_THREADS;
  if (!Common_Event_Tools::initializeEventDispatch (configuration_in.dispatchConfiguration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_Event_Tools::initializeEventDispatch(), returning\n")));
    goto clean;
  } // end IF

  // step0c: initialize signal handling
  //CBData_in.configuration->signalHandlerConfiguration.hasUI =
  //  !interfaceDefinitionFile_in.empty ();
  configuration_in.signalHandlerConfiguration.dispatchState =
    &event_dispatch_state_s;
  //configuration.signalHandlerConfiguration.statisticReportingHandler =
  //  connection_manager_p;
  //configuration.signalHandlerConfiguration.statisticReportingTimerID = timer_id;
  if (!signalHandler_in.initialize (configuration_in.signalHandlerConfiguration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to initialize signal handler, returning\n")));
    goto clean;
  } // end IF
  if (!Common_Signal_Tools::initialize (COMMON_SIGNAL_DEFAULT_DISPATCH_MODE,
                                        signalSet_in,
                                        ignoredSignalSet_in,
                                        &signalHandler_in,
                                        previousSignalActions_inout))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_Signal_Tools::initialize(), returning\n")));
    goto clean;
  } // end IF

  // intialize timers
  Common_Timer_Tools::configuration_.dispatch = COMMON_TIMER_DISPATCH_QUEUE;
    //useReactor_in ? COMMON_TIMER_DISPATCH_REACTOR : COMMON_TIMER_DISPATCH_PROACTOR;
  Common_Timer_Tools::configuration_.publishSeconds = true;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Common_Timer_Tools::configuration_.taskType = ACE_TEXT_ALWAYS_CHAR ("Playback");
  Common_Timer_Tools::configuration_.taskPriority = AVRT_PRIORITY_HIGH;
#endif // ACE_WIN32 || ACE_WIN64
  Common_Timer_Tools::initialize ();

  // step1a: start GTK event loop ?
  if (!UIDefinitionFileName_in.empty ())
  {
#if defined (GTK_USE)
    gtk_manager_p = COMMON_UI_GTK_MANAGER_SINGLETON::instance ();
    ACE_ASSERT (gtk_manager_p);
    gtk_manager_p->start (NULL);
    ACE_Time_Value timeout (0,
                            COMMON_UI_GTK_TIMEOUT_DEFAULT_MANAGER_INITIALIZATION_MS * 1000);
    int result = ACE_OS::sleep (timeout);
    if (result == -1)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_OS::sleep(%#T): \"%m\", continuing\n"),
                  &timeout));
    if (!gtk_manager_p->isRunning ())
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to start GTK event dispatch, returning\n")));
      goto clean;
    } // end IF
#endif // GTK_USE

#if defined (ACE_WIN32) || defined (ACE_WIN64)
    HWND window_p = GetConsoleWindow ();
    if (!window_p)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ::GetConsoleWindow(), returning\n")));
      goto clean;
    } // end IF
    BOOL was_visible_b = false;
    if (!showConsole_in)
      was_visible_b = ShowWindow (window_p, SW_HIDE);
    ACE_UNUSED_ARG (was_visible_b);
#endif
  } // end IF

  // *WARNING*: from this point on, clean up any remote connections !

  // step1: handle events (signals, incoming connections/data, timers, ...)
  // reactor/proactor event loop:
  // - dispatch connection attempts to acceptor
  // - dispatch socket events
  // timer events:
  // - perform statistics collecting/reporting

  // step1a: initialize worker(s)
  if (!Common_Event_Tools::startEventDispatch (event_dispatch_state_s))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to start event dispatch, returning\n")));

    // clean up
    //		{ // synch access
    //			ACE_Guard<ACE_Recursive_Thread_Mutex> aGuard(CBData_in.lock);

    //			for (Net_GTK_EventSourceIDsIterator_t iterator = CBData_in.event_source_ids.begin();
    //					 iterator != CBData_in.event_source_ids.end();
    //					 iterator++)
    //				g_source_remove(*iterator);
    //		} // end lock scope

    goto clean;
  } // end IF

#if defined (GTK_USE)
  gtk_manager_p->wait (false);
#endif // GTK_USE

  // step3: clean up
  connection_manager_p->stop (false, // wait ?
                              true); // high priority ?
  connection_manager_p->abort (false);
  connection_manager_p->wait ();
  connection_manager_2->stop (false, // wait ?
                              true); // high priority ?
  connection_manager_2->abort (false);
  connection_manager_2->wait ();
  connection_manager_3->stop (false, // wait ?
                              true); // high priority ?
  connection_manager_3->abort (false);
  connection_manager_3->wait ();

  Common_Event_Tools::finalizeEventDispatch (event_dispatch_state_s,
                                             true,   // wait ?
                                             false); // release singletons ?

  Common_Timer_Tools::finalize ();

  //if (!interfaceDefinitionFile_in.empty ())
  //{
  //  int result = event_handler_module.close (ACE_Module_Base::M_DELETE_NONE);
  //  if (result == -1)
  //    ACE_DEBUG ((LM_ERROR,
  //                ACE_TEXT ("%s: failed to ACE_Module::close (): \"%m\", continuing\n"),
  //                event_handler_module.name ()));
  //} // end IF

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Stream_MediaFramework_DirectDraw_Tools::finalize ();
#endif // ACE_WIN32 || ACE_WIN64

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("finished working...\n")));

  return;

clean:
  if (!UIDefinitionFileName_in.empty ())
#if defined (GTK_USE)
    COMMON_UI_GTK_MANAGER_SINGLETON::instance ()->stop (true,  // wait ?
                                                        true); // high priority ?
#else
    ;
#endif // GTK_USE
  Common_Event_Tools::finalizeEventDispatch (event_dispatch_state_s,
                                             true,   // wait ?
                                             false); // release singletons ?
  Common_Timer_Tools::finalize ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Stream_MediaFramework_DirectDraw_Tools::finalize ();
#endif // ACE_WIN32 || ACE_WIN64
}

void
do_print_version (const std::string& programName_in)
{
  NETWORK_TRACE (ACE_TEXT ("::do_print_version"));

  std::ostringstream converter;

  // compiler version string
  converter << ACE::compiler_major_version ();
  converter << ACE_TEXT_ALWAYS_CHAR (".");
  converter << ACE::compiler_minor_version ();
  converter << ACE_TEXT_ALWAYS_CHAR (".");
  converter << ACE::compiler_beta_version ();

  std::cout << programName_in
            << ACE_TEXT_ALWAYS_CHAR (" compiled with ")
            << ACE_TEXT_ALWAYS_CHAR (ACE::compiler_name ())
            << ACE_TEXT_ALWAYS_CHAR (" ")
            << converter.str ()
            << std::endl << std::endl;

  std::cout << ACE_TEXT_ALWAYS_CHAR ("libraries: ")
            << std::endl
#if defined (HAVE_CONFIG_H)
            << ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_NAME)
            << ACE_TEXT_ALWAYS_CHAR (": ")
            << ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_VERSION)
            << std::endl
#endif // HAVE_CONFIG_H
            ;

  converter.clear ();
  converter.str (ACE_TEXT_ALWAYS_CHAR (""));
  // ACE version string
  converter << ACE::major_version ();
  converter << ACE_TEXT_ALWAYS_CHAR (".");
  converter << ACE::minor_version ();
  converter << ACE_TEXT_ALWAYS_CHAR (".");
  converter << ACE::beta_version ();

  // *NOTE*: cannot use ACE_VERSION, as it doesn't contain the (potential) beta
  // version number... Need this, as the library soname is compared to this
  // string
  std::cout << ACE_TEXT_ALWAYS_CHAR ("ACE: ")
//             << ACE_VERSION
            << converter.str ()
            << std::endl;
}

int
ACE_TMAIN (int argc_in,
           ACE_TCHAR* argv_in[])
{
  NETWORK_TRACE (ACE_TEXT ("::main"));

  int result = -1;
  ACE_Profile_Timer process_profile;
  std::string path;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  bool show_console;
#endif // ACE_WIN32 || ACE_WIN64
  bool debug_parser;
  std::string configuration_path;
  std::string configuration_file;
  std::string output_file;
  std::string hostname;
  std::string ui_definition_file;
  bool log_to_file;
  unsigned short port;
  bool use_reactor;
  ACE_Time_Value statistic_reporting_interval;
  bool trace_information;
  std::string url;
  bool print_version_and_exit;
  bool use_hardware_codecs_b = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  bool use_pipewire_b = false;
#endif // ACE_WIN32 || ACE_WIN64
  ACE_INET_Addr address;
  bool use_ssl;
  struct Test_I_IceCastClient_Configuration configuration;
  struct Test_I_IceCastClient_UI_CBData ui_cb_data;
  ui_cb_data.configuration = &configuration;
#if defined (GTK_USE)
  std::string gtk_rc_file;
  Common_UI_GTK_Manager_t* gtk_manager_p = NULL;
#endif // GTK_USE
  std::string log_file_name;
  ACE_Sig_Set signal_set (false);
  ACE_Sig_Set ignored_signal_set (false);
  Common_SignalActions_t previous_signal_actions;
  ACE_Sig_Set previous_signal_mask (false); // fill ?
//  ACE_SYNCH_RECURSIVE_MUTEX* lock_2 = NULL;
#if defined (GTK_USE)
//  lock_2 = &state_r.subscribersLock;
#endif // GTK_USE
  Test_I_SignalHandler signal_handler;
#if defined (GTK_USE)
  Common_UI_GtkBuilderDefinition_t gtk_ui_definition;
  configuration.GTKConfiguration.argc = argc_in;
  configuration.GTKConfiguration.argv = argv_in;
  configuration.GTKConfiguration.CBData = &ui_cb_data;
  configuration.GTKConfiguration.eventHooks.finiHook =
    idle_finalize_UI_cb;
  configuration.GTKConfiguration.eventHooks.initHook =
    idle_initialize_UI_cb;
  configuration.GTKConfiguration.definition = &gtk_ui_definition;
#endif // GTK_USE
  ACE_High_Res_Timer timer;
  std::string working_time_string;
  ACE_Time_Value working_time;
  ACE_Profile_Timer::ACE_Elapsed_Time elapsed_time;
  ACE_Profile_Timer::Rusage elapsed_rusage;
  std::string user_time_string, system_time_string;
  ACE_Time_Value user_time, system_time;

  // step0: initialize
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  result = ACE::init ();
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE::init(): \"%m\", aborting\n")));
    return EXIT_FAILURE;
  } // end IF
#endif // ACE_WIN32 || ACE_WIN64
  process_profile.start ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Common_Tools::initialize (true,   // COM ?
                            false); // RNG ?
  MFStartup (MF_VERSION,
             MFSTARTUP_LITE);
#else
#if defined (LIBPIPEWIRE_SUPPORT)
  pw_init (&argc_in, &argv_in);
#endif // LIBPIPEWIRE_SUPPORT
  Common_Tools::initialize (false); // RNG ?
#endif // ACE_WIN32 || ACE_WIN64
  Common_File_Tools::initialize (ACE_TEXT_ALWAYS_CHAR (argv_in[0]));
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Stream_MediaFramework_Tools::initialize (STREAM_MEDIAFRAMEWORK_DIRECTSHOW);
  Stream_MediaFramework_DirectSound_Tools::initialize ();
#endif // ACE_WIN32 || ACE_WIN64

  // step1a set defaults
#if defined (GTK_USE)
  gtk_manager_p =
    COMMON_UI_GTK_MANAGER_SINGLETON::instance ();
  ACE_ASSERT (gtk_manager_p);
  Common_UI_GTK_State_t& state_r =
    const_cast<Common_UI_GTK_State_t&> (gtk_manager_p->getR ());
  ui_cb_data.UIState = &state_r;
#endif // GTK_USE
  Common_Logger_Queue_t logger;
  logger.initialize (&state_r.logQueue,
                     &state_r.logQueueLock);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  show_console = false;
#endif // ACE_WIN32 || ACE_WIN64
  debug_parser = COMMON_PARSER_DEFAULT_YACC_TRACE;
  configuration_path =
    Common_File_Tools::getConfigurationDataDirectory (ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_NAME),
                                                      ACE_TEXT_ALWAYS_CHAR (COMMON_LOCATION_TEST_I_SUBDIRECTORY),
                                                      true); // configuration-

#if defined (GTK_USE)
  gtk_rc_file = configuration_path;
  gtk_rc_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  gtk_rc_file += ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_RC_FILE);
#endif // GTK_USE
  output_file = Common_File_Tools::getTempDirectory ();
  output_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  output_file +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_DEFAULT_OUTPUT_FILE);
  ui_definition_file = configuration_path;
  ui_definition_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  ui_definition_file +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_GLADE_FILE);
  configuration_file = configuration_path;
  configuration_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  configuration_file += ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_INI_FILE);
  log_to_file = false;
  port = HTTP_DEFAULT_SERVER_PORT;
  use_reactor = (COMMON_EVENT_DEFAULT_DISPATCH == COMMON_EVENT_DISPATCH_REACTOR);
  statistic_reporting_interval =
    (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S ? ACE_Time_Value (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S, 0)
                                                   : ACE_Time_Value::zero);
  trace_information = false;
  url = ACE_TEXT_ALWAYS_CHAR (TEST_I_ICECAST_CLIENT_DEFAULT_URL);
  print_version_and_exit = false;
  use_ssl = false;
  ACE_OS::memset (&elapsed_rusage, 0, sizeof (elapsed_rusage));

  // step1b: parse/process/validate configuration
  if (!do_process_arguments (argc_in,
                             argv_in,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
                             show_console,
#endif // ACE_WIN32 || ACE_WIN64
                             debug_parser,
#if defined (GTK_USE)
                             gtk_rc_file,
#endif // GTK_USE
                             output_file,
                             ui_definition_file,
                             configuration_file,
                             log_to_file,
                             port,
                             use_reactor,
                             statistic_reporting_interval,
                             trace_information,
                             url,
                             print_version_and_exit,
                             use_hardware_codecs_b,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
                             use_pipewire_b,
#endif // ACE_WIN32 || ACE_WIN64
                             hostname,
                             address,
                             use_ssl))
  {
    do_print_usage (std::string (ACE_TEXT_ALWAYS_CHAR (ACE::basename (argv_in[0],
                                                                      ACE_DIRECTORY_SEPARATOR_CHAR))));
    goto error;
  } // end IF

  // step1c: validate arguments
  // *IMPORTANT NOTE*: iff the number of message buffers is limited, the
  //                   reactor/proactor thread could (dead)lock on the
  //                   allocator lock, as it cannot dispatch events that would
  //                   free slots
  if (TEST_I_MAX_MESSAGES)
    ACE_DEBUG ((LM_WARNING,
                ACE_TEXT ("limiting the number of message buffers could (!) lead to deadlocks --> make sure you know what you are doing...\n")));
  //if (use_reactor                      &&
  //    (number_of_dispatch_threads > 1) &&
  //    !use_thread_pool)
  //{ // *NOTE*: see also: man (2) select
  //  // *TODO*: verify this for MS Windows based systems
  //  ACE_DEBUG ((LM_WARNING,
  //              ACE_TEXT ("the select()-based reactor is not reentrant, using the thread-pool reactor instead...\n")));
  //  use_thread_pool = true;
  //} // end IF
  if ((!ui_definition_file.empty () &&
       !Common_File_Tools::isReadable (ui_definition_file))
#if defined (GTK_USE)
      || (!gtk_rc_file.empty () &&
          !Common_File_Tools::isReadable (gtk_rc_file)))//                       ||
#else
     )
#endif // GTK_USE
      //(use_reactor && (number_of_dispatch_threads > 1) && !use_thread_pool))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("invalid arguments, aborting\n")));
    do_print_usage (std::string (ACE_TEXT_ALWAYS_CHAR (ACE::basename (argv_in[0],
                                                                      ACE_DIRECTORY_SEPARATOR_CHAR))));
    goto error;
  } // end IF

  // step1d: initialize logging and/or tracing
  if (log_to_file)
  {
    log_file_name =
      Common_Log_Tools::getLogFilename (std::string (ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_NAME)),
                                        std::string (ACE_TEXT_ALWAYS_CHAR (ACE::basename (argv_in[0],
                                                                                          ACE_DIRECTORY_SEPARATOR_CHAR))));
    if (log_file_name.empty ())
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to Common_File_Tools::getLogFilename(), aborting\n")));
      goto error;
    } // end IF
  } // end IF
  if (!Common_Log_Tools::initialize (std::string (ACE_TEXT_ALWAYS_CHAR (ACE::basename (argv_in[0], ACE_DIRECTORY_SEPARATOR_CHAR))), // program name
                                     log_file_name,                                                                     // log file name
                                     false,                                                                             // log to syslog ?
                                     false,                                                                             // trace messages ?
                                     trace_information,                                                                 // debug messages ?
                                     NULL))                                                                             // (ui-) logger ?
//                                            (ui_definition_file.empty () ? NULL
//                                                                         : &logger)))                                          // (ui-) logger ?
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_Log_Tools::initialize(), aborting\n")));
    goto error;
  } // end IF

  // step1e: pre-initialize signal handling
  do_initialize_signals (true, // allow SIGUSR1/SIGBREAK
                         signal_set,
                         ignored_signal_set);
  if (!Common_Signal_Tools::preInitialize (signal_set,
                                           (use_reactor ? COMMON_SIGNAL_DISPATCH_REACTOR : COMMON_SIGNAL_DISPATCH_PROACTOR),
                                           true,  // using networking ?
                                           false, // using asynch timers ?
                                           previous_signal_actions,
                                           previous_signal_mask))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_Signal_Tools::preInitialize(), aborting\n")));
    goto error;
  } // end IF

  // step1f: handle specific program modes
  if (print_version_and_exit)
  {
    do_print_version (std::string (ACE_TEXT_ALWAYS_CHAR (ACE::basename (argv_in[0], ACE_DIRECTORY_SEPARATOR_CHAR))));

    Common_Signal_Tools::finalize ((use_reactor ? COMMON_SIGNAL_DISPATCH_REACTOR : COMMON_SIGNAL_DISPATCH_PROACTOR),
                                   previous_signal_actions,
                                   previous_signal_mask);
    Common_Log_Tools::finalize ();
    Common_Tools::finalize ();
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    result = ACE::fini ();
    if (result == -1)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE::fini(): \"%m\", continuing\n")));
#endif // ACE_WIN32 || ACE_WIN64
    return EXIT_SUCCESS;
  } // end IF

  // step1g: set process resource limits
  // *NOTE*: settings will be inherited by any child processes
  if (!Common_OS_Tools::setResourceLimits (false, // file descriptors
                                           true,  // stack traces
                                           true)) // pending signals
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_OS_Tools::setResourceLimits(), aborting\n")));
    goto error;
  } // end IF

#if defined (GTK_USE)
  // step1h: initialize GLIB / G(D|T)K[+] / GNOME ?
  if (!gtk_rc_file.empty ())
    ui_cb_data.configuration->GTKConfiguration.RCFiles.push_back (gtk_rc_file);
#endif // GTK_USE
  //Common_UI_GladeDefinition ui_definition (argc_in,
  //                                         argv_in);
  if (!ui_definition_file.empty ())
  {
    ui_cb_data.configuration = &configuration;
#if defined (GTK_USE)
//    ACE_ASSERT (CBData_in.UIState);
    state_r.builders[ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN)] =
      std::make_pair (ui_definition_file, static_cast<GtkBuilder*> (NULL));
    ui_cb_data.progressData.state = &state_r;
    //ui_cb_data.userData = &configuration.userData;
    if (!gtk_manager_p->initialize (configuration.GTKConfiguration))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to Common_UI_GTK_Manager::initialize(), aborting\n")));
      goto error;
    } // end IF
#endif // GTK_USE
  } // end IF

  configuration.dispatchConfiguration.dispatch =
    (use_reactor ? COMMON_EVENT_DISPATCH_REACTOR
                 : COMMON_EVENT_DEFAULT_DISPATCH);

  timer.start ();
  // step2: do actual work
  do_work (debug_parser,
           configuration_file,
           output_file,
           ui_definition_file,
           use_reactor,
           statistic_reporting_interval,
           url,
           address,
           use_hardware_codecs_b,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
           use_pipewire_b,
#endif // ACE_WIN32 || ACE_WIN64
           configuration,
           ui_cb_data,
           signal_set,
           ignored_signal_set,
           previous_signal_actions,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
           show_console,
#endif // ACE_WIN32 || ACE_WIN64
           signal_handler);
  timer.stop ();

  timer.elapsed_time (working_time);
  working_time_string = Common_Timer_Tools::periodToString (working_time);

  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT ("total working time (h:m:s.us): \"%s\"...\n"),
              ACE_TEXT (working_time_string.c_str ())));
  process_profile.stop ();

  // only process profile left to do
  elapsed_time.real_time = 0.0;
  elapsed_time.user_time = 0.0;
  elapsed_time.system_time = 0.0;
  result = process_profile.elapsed_time (elapsed_time);
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_Profile_Timer::elapsed_time: \"%m\", aborting\n")));
    goto error;
  } // end IF
  process_profile.elapsed_rusage (elapsed_rusage);
  user_time.set (elapsed_rusage.ru_utime);
  system_time.set (elapsed_rusage.ru_stime);
  user_time_string = Common_Timer_Tools::periodToString (user_time);
  system_time_string = Common_Timer_Tools::periodToString (system_time);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT (" --> Process Profile <--\nreal time = %A seconds\nuser time = %A seconds\nsystem time = %A seconds\n --> Resource Usage <--\nuser time used: %s\nsystem time used: %s\n"),
              elapsed_time.real_time,
              elapsed_time.user_time,
              elapsed_time.system_time,
              ACE_TEXT (user_time_string.c_str ()),
              ACE_TEXT (system_time_string.c_str ())));
#else
  ACE_DEBUG ((LM_DEBUG,
              ACE_TEXT (" --> Process Profile <--\nreal time = %A seconds\nuser time = %A seconds\nsystem time = %A seconds\n --> Resource Usage <--\nuser time used: %s\nsystem time used: %s\nmaximum resident set size = %d\nintegral shared memory size = %d\nintegral unshared data size = %d\nintegral unshared stack size = %d\npage reclaims = %d\npage faults = %d\nswaps = %d\nblock input operations = %d\nblock output operations = %d\nmessages sent = %d\nmessages received = %d\nsignals received = %d\nvoluntary context switches = %d\ninvoluntary context switches = %d\n"),
              elapsed_time.real_time,
              elapsed_time.user_time,
              elapsed_time.system_time,
              ACE_TEXT (user_time_string.c_str ()),
              ACE_TEXT (system_time_string.c_str ()),
              elapsed_rusage.ru_maxrss,
              elapsed_rusage.ru_ixrss,
              elapsed_rusage.ru_idrss,
              elapsed_rusage.ru_isrss,
              elapsed_rusage.ru_minflt,
              elapsed_rusage.ru_majflt,
              elapsed_rusage.ru_nswap,
              elapsed_rusage.ru_inblock,
              elapsed_rusage.ru_oublock,
              elapsed_rusage.ru_msgsnd,
              elapsed_rusage.ru_msgrcv,
              elapsed_rusage.ru_nsignals,
              elapsed_rusage.ru_nvcsw,
              elapsed_rusage.ru_nivcsw));
#endif // ACE_WIN32 || ACE_WIN64

  Common_Signal_Tools::finalize ((use_reactor ? COMMON_SIGNAL_DISPATCH_REACTOR
                                              : COMMON_SIGNAL_DISPATCH_PROACTOR),
                                 previous_signal_actions,
                                 previous_signal_mask);
  Common_Log_Tools::finalize ();
  Common_Tools::finalize ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  result = ACE::fini ();
  if (result == -1)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE::fini(): \"%m\", continuing\n")));
  MFShutdown ();
#else
#if defined (LIBPIPEWIRE_SUPPORT)
  pw_deinit ();
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64

  return EXIT_SUCCESS;

error:
  Common_Signal_Tools::finalize ((use_reactor ? COMMON_SIGNAL_DISPATCH_REACTOR
                                              : COMMON_SIGNAL_DISPATCH_PROACTOR),
                                 previous_signal_actions,
                                 previous_signal_mask);
  Common_Log_Tools::finalize ();
  Common_Tools::finalize ();
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  result = ACE::fini ();
  if (result == -1)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE::fini(): \"%m\", continuing\n")));
  MFShutdown ();
#else
#if defined (LIBPIPEWIRE_SUPPORT)
  pw_deinit ();
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64
  return EXIT_FAILURE;
} // end main
