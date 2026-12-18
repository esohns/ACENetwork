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

#include <cstdio>
#include <iostream>
#include <string>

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

#include "stream_misc_defines.h"

#include "stream_vis_defines.h"

#if defined (HAVE_CONFIG_H)
#include "ACENetwork_config.h"
#endif // HAVE_CONFIG_H

#include "net_common_tools.h"
#include "net_defines.h"
#include "net_macros.h"

#include "net_client_defines.h"

#include "http_defines.h"

#include "test_i_common.h"
#include "test_i_common_modules.h"
#define EOF (-1)
#include "test_i_connection_common.h"
#include "test_i_connection_manager_common.h"
#include "test_i_connection_stream.h"
#include "test_i_defines.h"
#include "test_i_eventhandler.h"
#include "test_i_message.h"
#include "test_i_session_message.h"
#include "test_i_signalhandler.h"
#include "test_i_stream.h"
#if defined (GTK_SUPPORT)
#include "test_i_gtk_callbacks.h"
#endif // GTK_SUPPORT

#include "test_i_url_stream_load_common.h"
#include "test_i_url_stream_load_defines.h"

const char stream_name_string_[] = ACE_TEXT_ALWAYS_CHAR ("ConnectionStream");
//const char stream_name_string_1b[] = ACE_TEXT_ALWAYS_CHAR ("VideoConnectionStream");
const char stream_name_string_1c[] = ACE_TEXT_ALWAYS_CHAR ("M3UStream");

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
    ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_OUTPUT_FILE);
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
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-u [URL]  : stream URL [")
            << ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_URL)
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
  std::cout << ACE_TEXT_ALWAYS_CHAR ("-z        : use hardware decoder [")
            << false
            << ACE_TEXT_ALWAYS_CHAR ("]")
            << std::endl;
}

bool
do_process_arguments (int argc_in,
                      ACE_TCHAR** argv_in, // cannot be const...
#if defined (ACE_WIN32) || defined (ACE_WIN64)
                      bool& showConsole_out,
#endif // ACE_WIN32 || ACE_WIN64
                      bool& debugParser_out,
#if defined (GTK_USE)
                      std::string& GtkRcFileName_out,
#endif // GTK_USE
                      std::string& fileName_out,
                      std::string& UIDefinitonFileName_out,
                      bool& logToFile_out,
                      unsigned short& port_out,
                      bool& useReactor_out,
                      ACE_Time_Value& statisticReportingInterval_out,
                      bool& traceInformation_out,
                      std::string& URL_out,
                      bool& printVersionAndExit_out,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
                      bool& usePipewire_out,
#endif // ACE_WIN32 || ACE_WIN64
                      bool& useHardwareDecoder_out,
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
#endif // ACE_WIN32 || ACE_WIN64
  debugParser_out = COMMON_PARSER_DEFAULT_YACC_TRACE;
#if defined (GTK_USE)
  GtkRcFileName_out = configuration_path;
  GtkRcFileName_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  GtkRcFileName_out += ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_RC_FILE);
#endif // GTK_USE
  fileName_out = temp_directory;
  fileName_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  fileName_out +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_OUTPUT_FILE);
  UIDefinitonFileName_out = configuration_path;
  UIDefinitonFileName_out += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  UIDefinitonFileName_out +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_GLADE_FILE);
  logToFile_out = false;
  port_out = 0;
  useReactor_out = (COMMON_EVENT_DEFAULT_DISPATCH == COMMON_EVENT_DISPATCH_REACTOR);
  statisticReportingInterval_out =
    (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S ? ACE_Time_Value (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S, 0)
                                                   : ACE_Time_Value::zero);
  traceInformation_out = false;
  URL_out = ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_URL);
  printVersionAndExit_out = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  usePipewire_out = false;
#endif // ACE_WIN32 || ACE_WIN64
  useHardwareDecoder_out = false;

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
  std::string options_string = ACE_TEXT_ALWAYS_CHAR ("de:f:g:lrs:tu:vz");
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  options_string += ACE_TEXT_ALWAYS_CHAR ("c");
#else
  options_string += ACE_TEXT_ALWAYS_CHAR ("w");
#endif // ACE_WIN32 || ACE_WIN64
  ACE_Get_Opt argument_parser (argc_in,
                               argv_in,
                               ACE_TEXT_CHAR_TO_TCHAR (options_string.c_str ()),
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
        useHardwareDecoder_out = true;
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
                    argument_parser.last_option ()));
        return false;
      }
      case 0:
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("found long option \"%s\", aborting\n"),
                    argument_parser.long_option ()));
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

void
do_work (bool debugParser_in,
         const std::string& fileName_in,
         const std::string& UIDefinitionFileName_in,
         bool useReactor_in,
         const ACE_Time_Value& statisticReportingInterval_in,
         const std::string& URL_in,
         const ACE_INET_Addr& remoteHost_in,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
         bool usePipewire_in,
#endif // ACE_WIN32 || ACE_WIN64
         bool useHardwareDecoder_in,
         struct Test_I_URLStreamLoad_Configuration& configuration_in,
         struct Test_I_URLStreamLoad_UI_CBData& CBData_in,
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

  Test_I_EventHandler message_handler (&CBData_in); // audio connection-
  Test_I_EventHandler_1b message_handler_1b (&CBData_in); // video connection-
  Test_I_EventHandler_1c message_handler_1c (&CBData_in); // m3u connection-
  Test_I_EventHandler_1d message_handler_1d (&CBData_in); // A/V connection-
  Test_I_EventHandler_2 message_handler_2 (&CBData_in); // A/V processing-
  Test_I_MessageHandler_Module event_handler_module (NULL,
                                                     ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));
  Test_I_MessageHandler_Module event_handler_module_1b (NULL,
                                                        ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));
  Test_I_MessageHandler_Module event_handler_module_1c (NULL,
                                                        ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));
  Test_I_MessageHandler_Module event_handler_module_1d (NULL,
                                                        ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));
  Test_I_MessageHandler_Module event_handler_module_2 (NULL,
                                                       ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_MESSAGEHANDLER_DEFAULT_NAME_STRING));

  struct Common_Parser_FlexAllocatorConfiguration allocator_configuration;
  allocator_configuration.defaultBufferSize =
    TEST_I_URLSTREAMLOAD_DEFAULT_BUFFER_SIZE;
  allocator_configuration.paddingBytes = AV_INPUT_BUFFER_PADDING_SIZE;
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
  Test_I_URLStreamLoad_MessageQueue_t audio_queue (NET_STREAM_MAX_MESSAGES, // --> unlimited
                                                   NULL);
  Test_I_URLStreamLoad_MessageQueue_t video_queue (NET_STREAM_MAX_MESSAGES, // --> unlimited
                                                   NULL);
  Test_I_URLStreamLoad_MessageQueue_t av_queue (NET_STREAM_MAX_MESSAGES, // --> unlimited
                                                NULL);
  Test_I_URLStreamLoad_MessageQueue_t av_output_queue (NET_STREAM_MAX_MESSAGES, // --> unlimited
                                                       NULL);
  Test_I_URLStreamLoad_MessageQueue_t audio_input_queue (NET_STREAM_MAX_MESSAGES, // --> unlimited
                                                         NULL);
  Test_I_AudioStream audio_stream;
  Test_I_VideoStream video_stream;
  Test_I_AVStream av_stream;
  Test_I_AV_Output_Stream av_output_stream;
  CBData_in.AudioStream = &audio_stream;
  CBData_in.VideoStream = &video_stream;
  CBData_in.AVStream = &av_stream;
  CBData_in.AVOutputStream = &av_output_stream;

  // *********************** socket configuration data ************************
  Test_I_URLStreamLoad_ConnectionConfiguration_t connection_configuration;
  //connection_configuration.socketConfiguration.method = TLS_client_method ();
  //connection_configuration.socketConfiguration.minimalVersion = TLS1_3_VERSION;
  //connection_configuration.socketConfiguration.maximalVersion = TLS1_3_VERSION;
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

  Test_I_URLStreamLoad_ConnectionConfiguration_t connection_configuration_1b =
    connection_configuration;
  connection_configuration_1b.streamConfiguration =
    &configuration_in.streamConfiguration_1b;
  configuration_in.connectionConfigurations.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("1b"),
                                                                    &connection_configuration_1b));

  Test_I_URLStreamLoad_ConnectionConfiguration_t connection_configuration_1c =
    connection_configuration;
  connection_configuration_1c.streamConfiguration =
    &configuration_in.streamConfiguration_1c;
  configuration_in.connectionConfigurations.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("1c"),
                                                                    &connection_configuration_1c));

  Test_I_URLStreamLoad_ConnectionConfiguration_t connection_configuration_1d =
    connection_configuration;
  connection_configuration_1d.streamConfiguration =
    &configuration_in.streamConfiguration_1d;
  configuration_in.connectionConfigurations.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("1d"),
                                                                    &connection_configuration_1d));

  // ********************** stream configuration data **************************
  // ********************** parser configuration data **************************
#if defined (_DEBUG)
  configuration_in.parserConfiguration.debugParser = debugParser_in;
  if (debugParser_in)
    configuration_in.parserConfiguration.debugScanner = true;
  //configuration_in.parserConfiguration_1b.debugParser = debugParser_in;
  //if (debugParser_in)
  //  configuration_in.parserConfiguration_1b.debugScanner = true;
#endif // _DEBUG
  // ********************** module configuration data **************************
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  struct Stream_MediaFramework_ALSA_Configuration ALSA_configuration;
#if defined (LIBPIPEWIRE_SUPPORT)
  struct Stream_MediaFramework_Pipewire_Configuration pipewire_configuration;
  CBData_in.pipewireConfiguration = &pipewire_configuration;
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64

#if defined (FFMPEG_SUPPORT)
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_2; // A/V (encoder)
  codec_configuration_2.codecId = AV_CODEC_ID_H264;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  codec_configuration_2.codecName = ACE_TEXT_ALWAYS_CHAR ("h264_mf");
#endif // ACE_WIN32 || ACE_WIN64
  // codec_configuration_2.profile = AV_PROFILE_H264_HIGH;
  codec_configuration_2.profile = AV_PROFILE_H264_BASELINE;
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_3; // audio (decoder)
  codec_configuration_3.codecId = AV_CODEC_ID_OPUS;
  codec_configuration_3.delayOpen = true;
  codec_configuration_3.useParser = false; // *NOTE*: a setting of "true" does not work with "mp4a" (i.e. aac-) streams
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_4; // video (decoder)
  codec_configuration_4.codecId = AV_CODEC_ID_AV1;
  codec_configuration_4.delayOpen = true;
  codec_configuration_4.deviceType = AV_HWDEVICE_TYPE_D3D11VA;
  codec_configuration_4.format.videoFormat = AV_PIX_FMT_YUV420P;
  codec_configuration_4.useParser = false; // *NOTE*: a setting of "true" does not work with "mp4" (i.e. vp09-) streams
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_5a = // A/V (audio decoder)
    codec_configuration_3;
  struct Stream_MediaFramework_FFMPEG_CodecConfiguration codec_configuration_5b = // A/V (video decoder)
    codec_configuration_4;
#endif // FFMPEG_SUPPORT

  struct Stream_ModuleConfiguration module_configuration;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration; // audio connection-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_1b; // video connection-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_1c; // m3u connection-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_1c_b; // m3u parser
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_1d; // A/V connection-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_2; // A/V output processing-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_2a_video_resize;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_2b; // save video converter
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_2b_audio_injector;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_3; // audio processing-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_3_queuetarget;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_3_queuetarget_2;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_4; // video processing-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_4_queuetarget;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_5; // A/V processing-
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_5_video_decoder;
  struct Test_I_URLStreamLoad_ModuleHandlerConfiguration modulehandler_configuration_5_queuetarget;

  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration;
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_1b;
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_1c;
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_1d;
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_2; // A/V output processing-
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_3; // audio processing-
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_4; // video processing-
  struct Test_I_URLStreamLoad_StreamConfiguration stream_configuration_5; // A/V processing-

  modulehandler_configuration.allocatorConfiguration = &allocator_configuration;
  modulehandler_configuration.CBData = &CBData_in;
  modulehandler_configuration.computeThroughput = true;
  modulehandler_configuration.concurrency =
    STREAM_HEADMODULECONCURRENCY_CONCURRENT;
  modulehandler_configuration.connectionConfigurations =
    &configuration_in.connectionConfigurations;
  modulehandler_configuration.messageAllocator = &message_allocator;
  modulehandler_configuration.parserConfiguration =
    &configuration_in.parserConfiguration;
  modulehandler_configuration.queue = &audio_queue;
  modulehandler_configuration.subscriber = &message_handler;
  modulehandler_configuration.URL = URL_in;
  modulehandler_configuration.waitForConnect = true;

  stream_configuration.messageAllocator = &message_allocator;
  stream_configuration.module = &event_handler_module;
  configuration_in.streamConfiguration.initialize (module_configuration,
                                                   modulehandler_configuration,
                                                   stream_configuration);

  //--------------------------------------

  modulehandler_configuration_1b = modulehandler_configuration;
  modulehandler_configuration_1b.parserConfiguration =
    &configuration_in.parserConfiguration_1b;
  modulehandler_configuration_1b.queue = &video_queue;
  modulehandler_configuration_1b.subscriber = &message_handler_1b;

  stream_configuration_1b = stream_configuration;
  stream_configuration_1b.module = &event_handler_module_1b;
  configuration_in.streamConfiguration_1b.initialize (module_configuration,
                                                      modulehandler_configuration_1b,
                                                      stream_configuration_1b);

  //--------------------------------------

  modulehandler_configuration_1c = modulehandler_configuration;
  modulehandler_configuration_1c.defragmentMode = STREAM_DEFRAGMENT_CONDENSE;
  modulehandler_configuration_1c.parserConfiguration =
    &configuration_in.parserConfiguration_1c;
  modulehandler_configuration_1c.subscriber = &message_handler_1c;

  stream_configuration_1c = stream_configuration;
  stream_configuration_1c.module = &event_handler_module_1c;
  configuration_in.streamConfiguration_1c.initialize (module_configuration,
                                                      modulehandler_configuration_1c,
                                                      stream_configuration_1c);

  modulehandler_configuration_1c_b = modulehandler_configuration_1c;
  modulehandler_configuration_1c_b.parserConfiguration =
    &configuration_in.parserConfiguration_1c_2;
  configuration_in.streamConfiguration_1c.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_PARSER_DEFAULT_NAME_STRING),
                                                                  std::make_pair (&module_configuration,
                                                                                  &modulehandler_configuration_1c_b)));

  //--------------------------------------

  modulehandler_configuration_1d = modulehandler_configuration;
  modulehandler_configuration_1d.parserConfiguration =
    &configuration_in.parserConfiguration_1d;
  modulehandler_configuration_1d.queue = &av_queue;
  modulehandler_configuration_1d.subscriber = &message_handler_1d;

  stream_configuration_1d = stream_configuration;
  stream_configuration_1d.module = &event_handler_module_1d;
  configuration_in.streamConfiguration_1d.initialize (module_configuration,
                                                      modulehandler_configuration_1d,
                                                      stream_configuration_1d);

  //--------------------------------------

  modulehandler_configuration_3.allocatorConfiguration =
    &allocator_configuration;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  modulehandler_configuration_3.ALSAConfiguration = &ALSA_configuration;
#if defined (LIBPIPEWIRE_SUPPORT)
  modulehandler_configuration_3.pipewireConfiguration = &pipewire_configuration;
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64
  modulehandler_configuration_3.CBData = &CBData_in;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_3.codecConfiguration = &codec_configuration_3;
#endif // FFMPEG_SUPPORT
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_3.outputFormat.audio.channels = 2;
  modulehandler_configuration_3.outputFormat.audio.format = AV_SAMPLE_FMT_FLT;
  modulehandler_configuration_3.outputFormat.audio.sampleRate = 48000;
#endif // FFMPEG_SUPPORT
  modulehandler_configuration_3.concurrency =
    STREAM_HEADMODULECONCURRENCY_ACTIVE;
  //modulehandler_configuration.defragmentMode = STREAM_DEFRAGMENT_CONDENSE;
  modulehandler_configuration_3.inputFormat = ACE_TEXT_ALWAYS_CHAR ("webm");
  modulehandler_configuration_3.messageAllocator = &message_allocator;
//  modulehandler_configuration.statisticReportingInterval =
//    statisticReportingInterval_in;
  modulehandler_configuration_3.queue = &audio_queue;
  modulehandler_configuration_3.targetFileName = fileName_in;
  // ******************** (sub-)stream configuration data *********************
  //if (bufferSize_in)
  //  CBData_in.configuration->allocatorConfiguration.defaultBufferSize =
  //    bufferSize_in;

#if defined (FFMPEG_SUPPORT)
  stream_configuration_3.mediaType.audio.codecId = AV_CODEC_ID_OPUS;
  stream_configuration_3.mediaType.audio.format = AV_SAMPLE_FMT_FLTP;
#endif // FFMPEG_SUPPORT
  stream_configuration_3.messageAllocator = &message_allocator;
  stream_configuration_3.printFinalReport = true;
  stream_configuration_3.useHardwareDecoder = useHardwareDecoder_in;
  configuration_in.streamConfiguration_3.initialize (module_configuration,
                                                     modulehandler_configuration_3,
                                                     stream_configuration_3);

  modulehandler_configuration_3_queuetarget = modulehandler_configuration_3;
  modulehandler_configuration_3_queuetarget.queue = &av_output_queue;
  configuration_in.streamConfiguration_3.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_QUEUE_SINK_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_3_queuetarget)));

  modulehandler_configuration_3_queuetarget_2 = modulehandler_configuration_3;
  modulehandler_configuration_3_queuetarget_2.queue = &audio_input_queue;
  configuration_in.streamConfiguration_3.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("QueueTarget_2"),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_3_queuetarget_2)));

  //--------------------------------------

  modulehandler_configuration_4 = modulehandler_configuration_3;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_4.codecConfiguration = &codec_configuration_4;
#endif // FFMPEG_SUPPORT
  modulehandler_configuration_4.inputFormat = ACE_TEXT_ALWAYS_CHAR ("mp4");
#if defined (FFMPEG_SUPPORT)
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  modulehandler_configuration_4.outputFormat.video.format = AV_PIX_FMT_RGB24;
#else
  modulehandler_configuration_4.outputFormat.video.format = AV_PIX_FMT_BGRA;
#endif // ACE_WIN32 || ACE_WIN64
#endif // FFMPEG_SUPPORT
  modulehandler_configuration_4.queue = &video_queue;

  stream_configuration_4 = stream_configuration_3;
#if defined (FFMPEG_SUPPORT)
  stream_configuration_4.mediaType.video.codecId = AV_CODEC_ID_AV1;
  stream_configuration_4.mediaType.video.frameRate = { 25, 1 };
  stream_configuration_4.mediaType.video.resolution = { 640, 360 };
#endif // FFMPEG_SUPPORT
  configuration_in.streamConfiguration_4.initialize (module_configuration,
                                                     modulehandler_configuration_4,
                                                     stream_configuration_4);

  modulehandler_configuration_4_queuetarget = modulehandler_configuration_4;
  modulehandler_configuration_4_queuetarget.queue = &av_output_queue;
  configuration_in.streamConfiguration_4.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_QUEUE_SINK_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_4_queuetarget)));

  //--------------------------------------

  modulehandler_configuration_5 = modulehandler_configuration_3;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_5.codecConfiguration = &codec_configuration_5a;
#endif // FFMPEG_SUPPORT
  modulehandler_configuration_5.inputFormat = ACE_TEXT_ALWAYS_CHAR ("mp4");
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_5.outputFormat.audio.channels = 2;
  modulehandler_configuration_5.outputFormat.audio.format = AV_SAMPLE_FMT_FLT;
  modulehandler_configuration_5.outputFormat.audio.sampleRate = 48000;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  modulehandler_configuration_5.outputFormat.video.format = AV_PIX_FMT_RGB24;
#else
  modulehandler_configuration_5.outputFormat.video.format = AV_PIX_FMT_BGRA;
#endif // ACE_WIN32 || ACE_WIN64
#endif // FFMPEG_SUPPORT
  modulehandler_configuration_5.queue = &av_queue;

  stream_configuration_5 = stream_configuration_3;
#if defined (FFMPEG_SUPPORT)
  stream_configuration_5.mediaType.audio.codecId = AV_CODEC_ID_OPUS;
  stream_configuration_5.mediaType.audio.format = AV_SAMPLE_FMT_FLTP;
  stream_configuration_5.mediaType.video.codecId = AV_CODEC_ID_AV1;
  stream_configuration_5.mediaType.video.frameRate = { 25, 1 };
  stream_configuration_5.mediaType.video.resolution = { 640, 360 };
#endif // FFMPEG_SUPPORT
  configuration_in.streamConfiguration_5.initialize (module_configuration,
                                                     modulehandler_configuration_5,
                                                     stream_configuration_5);

  modulehandler_configuration_5_video_decoder = modulehandler_configuration_5;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_5_video_decoder.codecConfiguration =
    &codec_configuration_5b;
#endif // FFMPEG_SUPPORT
  configuration_in.streamConfiguration_5.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_DECODER_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_5_video_decoder)));

  modulehandler_configuration_5_queuetarget = modulehandler_configuration_5;
  modulehandler_configuration_5_queuetarget.queue = &av_output_queue;
  configuration_in.streamConfiguration_5.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_QUEUE_SINK_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_5_queuetarget)));

  //--------------------------------------

  modulehandler_configuration_2 = modulehandler_configuration_3;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_2.codecConfiguration = &codec_configuration_2;
#endif // FFMPEG_SUPPORT
  struct Stream_Miscellaneous_DelayConfiguration delay_configuration;
  delay_configuration.averageTokensPerInterval = 1; // frames per second
  delay_configuration.catchUp = true;
  delay_configuration.isMultimediaTask = true;
  delay_configuration.mode = STREAM_MISCELLANEOUS_DELAY_MODE_SCHEDULER;
  modulehandler_configuration_2.delayConfiguration = &delay_configuration;
//  modulehandler_configuration_2.statisticReportingInterval =
//    statisticReportingInterval_in;
  modulehandler_configuration_2.handleResize = false;
  modulehandler_configuration_2.queue = &av_output_queue;
  modulehandler_configuration_2.subscriber = &message_handler_2;
  modulehandler_configuration_2.targetFileName = fileName_in;

  stream_configuration_2 = stream_configuration_3;
#if defined (FFMPEG_SUPPORT)
  stream_configuration_2.mediaType.audio.channels = 2;
  stream_configuration_2.mediaType.audio.format = AV_SAMPLE_FMT_FLT;
  stream_configuration_2.mediaType.audio.sampleRate = 48000;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  stream_configuration_2.mediaType.video.format = AV_PIX_FMT_RGB24;
#else
  stream_configuration_2.mediaType.video.format = AV_PIX_FMT_BGRA;
#endif // ACE_WIN32 || ACE_WIN64
  stream_configuration_2.mediaType.video.frameRate = { 25, 1 };
  stream_configuration_2.mediaType.video.resolution = { 640, 360 };
#endif // FFMPEG_SUPPORT
  stream_configuration_2.module = &event_handler_module_2;
  stream_configuration_2.printFinalReport = true;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  if (usePipewire_in)
    stream_configuration_2.renderer = STREAM_DEVICE_RENDERER_PIPEWIRE;
#endif // ACE_WIN32 || ACE_WIN64
  configuration_in.streamConfiguration_2.initialize (module_configuration,
                                                     modulehandler_configuration_2,
                                                     stream_configuration_2);

  modulehandler_configuration_2a_video_resize = modulehandler_configuration_2;
  modulehandler_configuration_2a_video_resize.handleResize = true;
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2a_video_resize)));

  modulehandler_configuration_2b = modulehandler_configuration_2;
#if defined (FFMPEG_SUPPORT)
  modulehandler_configuration_2b.outputFormat.video.format = AV_PIX_FMT_NV12;
#endif // FFMPEG_SUPPORT
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_CONVERTER_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2b)));

  modulehandler_configuration_2b_audio_injector = modulehandler_configuration_2;
  modulehandler_configuration_2b_audio_injector.queue = &audio_input_queue;
  configuration_in.streamConfiguration_2.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (STREAM_MISC_INJECTOR_DEFAULT_NAME_STRING),
                                                                 std::make_pair (&module_configuration,
                                                                                 &modulehandler_configuration_2b_audio_injector)));

  // step0c: initialize connection manager
  Test_I_ConnectionManager_t* connection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (connection_manager_p);
  connection_manager_p->initialize (std::numeric_limits<unsigned int>::max (),
                                    ACE_Time_Value (0, NET_STATISTIC_DEFAULT_VISIT_INTERVAL_MS * 1000));

#if defined (GTK_USE)
  Common_UI_GTK_Manager_t* gtk_manager_p = NULL;
#endif // GTK_USE
  struct Common_EventDispatchState event_dispatch_state_s;
  event_dispatch_state_s.configuration =
    &configuration_in.dispatchConfiguration;

  // step0b: initialize event dispatch
  configuration_in.dispatchConfiguration.numberOfReactorThreads =
    ((configuration_in.dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR) ? TEST_I_DEFAULT_NUMBER_OF_CLIENT_DISPATCH_THREADS
                                                                                        : 0);
  configuration_in.dispatchConfiguration.numberOfProactorThreads =
    ((configuration_in.dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_PROACTOR) ? TEST_I_DEFAULT_NUMBER_OF_CLIENT_DISPATCH_THREADS 
                                                                                         : 0);
  if (!Common_Event_Tools::initializeEventDispatch (configuration_in.dispatchConfiguration))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Common_Event_Tools::initializeEventDispatch(), returning\n")));
    goto clean;
  } // end IF

  // step0c: initialize signal handling
  configuration_in.signalHandlerConfiguration.dispatchState =
    &event_dispatch_state_s;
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
    //(configuration_in.dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR ? COMMON_TIMER_DISPATCH_REACTOR
    //                                                                                  : COMMON_TIMER_DISPATCH_PROACTOR);
  Common_Timer_Tools::configuration_.publishSeconds = true;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  Common_Timer_Tools::configuration_.taskType =
    ACE_TEXT_ALWAYS_CHAR ("Playback");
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

  Common_Event_Tools::finalizeEventDispatch (event_dispatch_state_s,
                                             true,   // wait ?
                                             false); // close singletons ?

  Common_Timer_Tools::finalize ();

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
                                             false); // close singletons ?
  Common_Timer_Tools::finalize ();
}

COMMON_DEFINE_PRINTVERSION_FUNCTION (do_print_version, NETWORK_MAKE_VERSION_STRING_VARIABLE (programName_in, ACE_TEXT_ALWAYS_CHAR (ACENetwork_PACKAGE_VERSION_FULL), version_string), version_string)

int
ACE_TMAIN (int argc_in,
           ACE_TCHAR* argv_in[])
{
  NETWORK_TRACE (ACE_TEXT ("::main"));

  int result = -1;
  ACE_Profile_Timer process_profile;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  bool show_console;
#endif // ACE_WIN32 || ACE_WIN64
  bool debug_parser;
  std::string configuration_path;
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
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  bool use_pipewire_b;
#endif // ACE_WIN32 || ACE_WIN64
  bool use_hardware_decoder_b;
  ACE_INET_Addr address;
  bool use_ssl;
  struct Test_I_URLStreamLoad_Configuration configuration;
  struct Test_I_URLStreamLoad_UI_CBData ui_cb_data;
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
  Common_Tools::initialize (false,  // COM ?
                            false); // RNG ?
  Stream_MediaFramework_DirectSound_Tools::initialize ();
#else
#if defined (LIBPIPEWIRE_SUPPORT)
  pw_init (&argc_in, &argv_in);
#endif // LIBPIPEWIRE_SUPPORT
  Common_Tools::initialize (false); // RNG ?
#endif // ACE_WIN32 || ACE_WIN64
  Common_File_Tools::initialize (ACE_TEXT_ALWAYS_CHAR (argv_in[0]));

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
    ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_OUTPUT_FILE);
  ui_definition_file = configuration_path;
  ui_definition_file += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  ui_definition_file +=
    ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DEFAULT_GLADE_FILE);
  log_to_file = false;
  port = HTTP_DEFAULT_SERVER_PORT;
  use_reactor = (COMMON_EVENT_DEFAULT_DISPATCH == COMMON_EVENT_DISPATCH_REACTOR);
  statistic_reporting_interval =
    (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S ? ACE_Time_Value (STREAM_DEFAULT_STATISTIC_REPORTING_INTERVAL_S, 0)
                                                   : ACE_Time_Value::zero);
  trace_information = false;
  url = ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_URL);
  print_version_and_exit = false;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  use_pipewire_b = false;
#endif // ACE_WIN32 || ACE_WIN64
  use_hardware_decoder_b = false;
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
                             log_to_file,
                             port,
                             use_reactor,
                             statistic_reporting_interval,
                             trace_information,
                             url,
                             print_version_and_exit,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
                             use_pipewire_b,
#endif // ACE_WIN32 || ACE_WIN64
                             use_hardware_decoder_b,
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
           output_file,
           ui_definition_file,
           use_reactor,
           statistic_reporting_interval,
           url,
           address,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
           use_pipewire_b,
#endif // ACE_WIN32 || ACE_WIN64
           use_hardware_decoder_b,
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
#else
#if defined (LIBPIPEWIRE_SUPPORT)
  pw_deinit ();
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64
  return EXIT_FAILURE;
} // end main
