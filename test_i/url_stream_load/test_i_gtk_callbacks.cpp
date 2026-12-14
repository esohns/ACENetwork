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

#include "test_i_gtk_callbacks.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "iphlpapi.h"
#else
#include "netinet/ether.h"
#include "ifaddrs.h"
#endif // ACE_WIN32 || ACE_WIN64

#if defined (RAPIDJSON_SUPPORT)
#include "document.h"
#endif // RAPIDJSON_SUPPORT

#if defined (FFMPEG_SUPPORT)
#ifdef __cplusplus
extern "C"
{
#include "libavcodec/codec_id.h"
}
#endif /* __cplusplus */
#endif // FFMPEG_SUPPORT

#include "gdk/gdkkeysyms.h"

#include <limits>
#include <sstream>

#include "ace/Guard_T.h"
#include "ace/Synch_Traits.h"

#include "common_file_tools.h"
#include "common_process_tools.h"
#include "common_string_tools.h"

#include "common_timer_manager.h"

#include "common_ui_gtk_common.h"
#include "common_ui_gtk_defines.h"
#include "common_ui_gtk_manager_common.h"
#include "common_ui_gtk_tools.h"

#include "stream_dec_defines.h"

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#include "stream_lib_guids.h"
#else
#if defined (LIBPIPEWIRE_SUPPORT)
#include "stream_lib_pipewire_tools.h"
#endif // LIBPIPEWIRE_SUPPORT
#endif // ACE_WIN32 || ACE_WIN64

#include "stream_vis_defines.h"
#include "stream_vis_iresize.h"

#include "net_macros.h"

#include "net_client_common_tools.h"

#include "test_i_common.h"
#include "test_i_defines.h"

#include "test_i_connection_common.h"
#include "test_i_connection_manager_common.h"
#include "test_i_connection_stream.h"
#include "test_i_message.h"
#include "test_i_session_message.h"
#include "test_i_stream.h"
#include "test_i_url_stream_load_common.h"
#include "test_i_url_stream_load_defines.h"

// initialize statics
static bool un_toggling_connect = false;

/////////////////////////////////////////

std::string
executeYtdl (const std::string& URL_in)
{
  NETWORK_TRACE (ACE_TEXT ("executeYtdl"));

  std::string result;

  std::string yt_dlp_executable;
#if defined (_DEBUG)
  char* lib_root_p =
    ACE_OS::getenv (ACE_TEXT_ALWAYS_CHAR (COMMON_ENVIRONMENT_DIRECTORY_ROOT_LIB));
  ACE_ASSERT (lib_root_p);
  yt_dlp_executable = lib_root_p;
  yt_dlp_executable += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  yt_dlp_executable +=
    ACE_TEXT_ALWAYS_CHAR (COMMON_LOCATION_PARENT_SUBDIRECTORY);
  yt_dlp_executable += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  yt_dlp_executable +=
    ACE_TEXT_ALWAYS_CHAR (COMMON_LOCATION_EXECUTABLE_SUBDIRECTORY);
#else
  yt_dlp_executable = Common_File_Tools::getWorkingDirectory ();
  yt_dlp_executable += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  yt_dlp_executable +=
    ACE_TEXT_ALWAYS_CHAR (COMMON_LOCATION_EXECUTABLE_SUBDIRECTORY);
#endif // _DEBUG
  yt_dlp_executable += ACE_DIRECTORY_SEPARATOR_CHAR_A;
  yt_dlp_executable += ACE_TEXT_ALWAYS_CHAR ("yt-dlp");
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  yt_dlp_executable += ACE_TEXT_ALWAYS_CHAR (".exe");
#elif defined (ACE_LINUX)
  yt_dlp_executable += ACE_TEXT_ALWAYS_CHAR ("_linux");
#endif // ACE_WIN32 || ACE_WIN64 || ACE_LINUX
  ACE_ASSERT (Common_File_Tools::isExecutable (yt_dlp_executable));

  std::string command_string = yt_dlp_executable +
                               ACE_TEXT_ALWAYS_CHAR (" --dump-json") +
//                               ACE_TEXT_ALWAYS_CHAR (" -S vcodec:h264") + // *NOTE*: vp9-in-mp4 doesn't currently work
//                               ACE_TEXT_ALWAYS_CHAR (" --extractor-args \"youtube:player_client=android\"") + 
                               ACE_TEXT_ALWAYS_CHAR (" \"") + URL_in + ACE_TEXT_ALWAYS_CHAR ("\"");
  int status_i = 0;
  Common_Process_Tools::command (command_string,
                                 status_i,
                                 result,
                                 true); // return stdout ?

  return result;
}

//////////////////////////////////////////

gboolean
idle_handle_redirect_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_handle_redirect_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_Redirect_CBData* cb_data_p =
    static_cast<struct Test_I_URLStreamLoad_Redirect_CBData*> (userData_in);
  ACE_ASSERT (cb_data_p);
  struct Test_I_URLStreamLoad_UI_CBData* data_p = cb_data_p->CBData;
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  // update configuration
  bool is_audio_b = (cb_data_p->handle == data_p->audioHandle);

  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1 =
    data_p->configuration->streamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1 != data_p->configuration->streamConfiguration.end ());
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1b =
    data_p->configuration->streamConfiguration_1b.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1b != data_p->configuration->streamConfiguration_1b.end ());
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1c =
    data_p->configuration->streamConfiguration_1c.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1c != data_p->configuration->streamConfiguration_1c.end ());
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1d =
    data_p->configuration->streamConfiguration_1d.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1d != data_p->configuration->streamConfiguration_1d.end ());

  ACE_INET_Addr host_address;
  std::string hostname_string, hostname_string_temp, URI_string;
  bool use_SSL = false;
  if (!HTTP_Tools::parseURL (cb_data_p->URL,
                             host_address,
                             hostname_string,
                             URI_string,
                             use_SSL))
  {
    ACE_DEBUG ((LM_ERROR,
               ACE_TEXT ("failed to HTTP_Tools::parseURL(\"%s\"), returning\n"),
               ACE_TEXT (cb_data_p->URL.c_str ())));
    delete cb_data_p;
    return G_SOURCE_REMOVE;
  } // end IF
  if (is_audio_b)
    (*iterator_1).second.second->URL = cb_data_p->URL;
  else
  {
    if (data_p->isCombinedAVStream)
      (*iterator_1d).second.second->URL = cb_data_p->URL;
    else
    {
      (*iterator_1b).second.second->URL = cb_data_p->URL;
      (*iterator_1c).second.second->URL = cb_data_p->URL;
    } // end ELSE
  } // end ELSE

  // select connector
  Net_ConnectionConfigurationsIterator_t iterator_1_ =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1_ != data_p->configuration->connectionConfigurations.end ());
  Net_ConnectionConfigurationsIterator_t iterator_1b_ =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1b"));
  ACE_ASSERT (iterator_1b_ != data_p->configuration->connectionConfigurations.end ());
  Net_ConnectionConfigurationsIterator_t iterator_1c_ =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1c"));
  ACE_ASSERT (iterator_1c_ != data_p->configuration->connectionConfigurations.end ());
  Net_ConnectionConfigurationsIterator_t iterator_1d_ =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1d"));
  ACE_ASSERT (iterator_1d_ != data_p->configuration->connectionConfigurations.end ());

  hostname_string_temp = hostname_string;
  std::string::size_type position =
    hostname_string_temp.find_last_of (':', std::string::npos);
  if (position == std::string::npos)
  {
    hostname_string_temp += ':';
    std::ostringstream converter;
    converter << (use_SSL ? HTTPS_DEFAULT_SERVER_PORT
                          : HTTP_DEFAULT_SERVER_PORT);
    hostname_string_temp += converter.str ();
  } // end IF
  int result;
  if (is_audio_b)
  {
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.hostname =
      hostname_string;
    result =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                             AF_INET);
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.useLoopBackDevice =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.address.is_loopback ();

    (*iterator_1).second.second->parserConfiguration->messageQueue = NULL;
  } // end IF
  else
  {
    if (data_p->isCombinedAVStream)
    {
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.hostname =
        hostname_string;
      result =
        static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                                AF_INET);
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.useLoopBackDevice =
        static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.address.is_loopback ();

      (*iterator_1d).second.second->parserConfiguration->messageQueue = NULL;
    } // end IF
    else
    {
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.hostname =
        hostname_string;
      result =
        static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                                AF_INET);
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.useLoopBackDevice =
        static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.address.is_loopback ();

      (*iterator_1b).second.second->parserConfiguration->messageQueue = NULL;

      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c_).second)->socketConfiguration.hostname =
        hostname_string;
      result =
        static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c_).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                                AF_INET);
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c_).second)->socketConfiguration.useLoopBackDevice =
        static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c_).second)->socketConfiguration.address.is_loopback ();

      (*iterator_1c).second.second->parserConfiguration->messageQueue = NULL;
    } // end ELSE
  } // end ELSE
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (hostname_string_temp.c_str ())));
    delete cb_data_p;
    return G_SOURCE_REMOVE;
  } // end IF

  struct Net_UserData user_data_s;
  Test_I_TCPConnector_t connector;
#if defined (SSL_SUPPORT)
  Test_I_SSLConnector_t ssl_connector;
#endif // SSL_SUPPORT
  Test_I_AsynchTCPConnector_t asynch_connector;
  Test_I_ConnectionManager_t::ICONNECTION_T* iconnection_p = NULL;

  Test_I_ConnectionManager_t::INTERFACE_T* iconnection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (iconnection_manager_p);

  // step3: connect to peer
  if (is_audio_b)
  {
    iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->audioHandle));
#else
      iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->audioHandle));
#endif // ACE_WIN32 || ACE_WIN64
    if (iconnection_p)
    {
      iconnection_p->abort ();
      iconnection_p->decrease (); iconnection_p = NULL;
    } // end IF
    data_p->audioHandle = ACE_INVALID_HANDLE;

    if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
    {
#if defined (SSL_SUPPORT)
      if (use_SSL)
        data_p->audioHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                                *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second),
                                                                user_data_s,
                                                                static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.address,
                                                                true,
                                                                true,
                                                                0);
      else
#endif // SSL_SUPPORT
        data_p->audioHandle = Net_Client_Common_Tools::connect (connector,
                                                                *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second),
                                                                user_data_s,
                                                                static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.address,
                                                                true,
                                                                true,
                                                                0);
    } // end IF
    else
    {
#if defined (SSL_SUPPORT)
      // *TODO*: add SSL support to the proactor framework
      ACE_ASSERT (!use_SSL);
#endif // SSL_SUPPORT
      data_p->audioHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second),
                                                              user_data_s,
                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1_).second)->socketConfiguration.address,
                                                              true,
                                                              true,
                                                              0);
    } // end ELSE
  } // end IF
  else
  {
    if (data_p->isCombinedAVStream)
    {
      iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
        iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->AVHandle));
#else
        iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->AVHandle));
#endif // ACE_WIN32 || ACE_WIN64
      if (iconnection_p)
      {
        iconnection_p->abort ();
        iconnection_p->decrease (); iconnection_p = NULL;
      } // end IF
      data_p->AVHandle = ACE_INVALID_HANDLE;

      if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
      {
#if defined (SSL_SUPPORT)
        if (use_SSL)
          data_p->AVHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                               *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second),
                                                               user_data_s,
                                                               static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.address,
                                                               true,
                                                               true,
                                                               0);
        else
#endif // SSL_SUPPORT
          data_p->AVHandle = Net_Client_Common_Tools::connect (connector,
                                                               *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second),
                                                               user_data_s,
                                                               static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.address,
                                                               true,
                                                               true,
                                                               0);
      } // end IF
      else
      {
#if defined (SSL_SUPPORT)
        // *TODO*: add SSL support to the proactor framework
        ACE_ASSERT (!use_SSL);
#endif // SSL_SUPPORT
        data_p->AVHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                             *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second),
                                                             user_data_s,
                                                             static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d_).second)->socketConfiguration.address,
                                                             true,
                                                             true,
                                                             0);
      } // end ELSE
    } // end IF
    else
    {
      iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
        iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->videoHandle));
#else
        iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->videoHandle));
#endif // ACE_WIN32 || ACE_WIN64
      if (iconnection_p)
      {
        iconnection_p->abort ();
        iconnection_p->decrease (); iconnection_p = NULL;
      } // end IF
      data_p->videoHandle = ACE_INVALID_HANDLE;

      if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
      {
#if defined (SSL_SUPPORT)
        if (use_SSL)
          data_p->videoHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                                  *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second),
                                                                  user_data_s,
                                                                  static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.address,
                                                                  true,
                                                                  true,
                                                                  0);
        else
#endif // SSL_SUPPORT
          data_p->videoHandle = Net_Client_Common_Tools::connect (connector,
                                                                  *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second),
                                                                  user_data_s,
                                                                  static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.address,
                                                                  true,
                                                                  true,
                                                                  0);
      } // end IF
      else
      {
#if defined (SSL_SUPPORT)
        // *TODO*: add SSL support to the proactor framework
        ACE_ASSERT (!use_SSL);
#endif // SSL_SUPPORT
        data_p->videoHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                                *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second),
                                                                user_data_s,
                                                                static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b_).second)->socketConfiguration.address,
                                                                true,
                                                                true,
                                                                0);
      } // end ELSE
    } // end ELSE
  } // end ELSE

  // clean up
  delete cb_data_p;

  return G_SOURCE_REMOVE;
} // idle_handle_redirect_cb

gboolean
idle_finalize_UI_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_finalize_UI_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);

  for (Common_UI_GTK_EventSourceIdsIterator_t iterator = data_p->UIState->eventSourceIds.begin ();
       iterator != data_p->UIState->eventSourceIds.end ();
       ++iterator)
    g_source_remove (*iterator);
  data_p->UIState->eventSourceIds.clear ();

#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (data_p->volumeControl)
  {
    data_p->volumeControl->Release (); data_p->volumeControl = NULL;
  } // end IF
#else
#if defined (LIBPIPEWIRE_SUPPORT)
  struct pw_thread_loop* dummy_p = NULL;
  if (data_p->pipewireConfiguration->loop)
    pw_thread_loop_lock (data_p->pipewireConfiguration->loop);
  Stream_MediaFramework_Pipewire_Tools::freeVolumeControl (dummy_p,
                                                           data_p->pipewireConfiguration->context,
                                                           data_p->pipewireConfiguration->core,
                                                           data_p->pipewireConfiguration->stream);
  if (data_p->pipewireConfiguration->loop)
  {
    pw_thread_loop_unlock (data_p->pipewireConfiguration->loop);
    pw_thread_loop_stop (data_p->pipewireConfiguration->loop);
    pw_thread_loop_destroy (data_p->pipewireConfiguration->loop); data_p->pipewireConfiguration->loop = NULL;
  } // end IF
  ACE_ASSERT (!data_p->pipewireConfiguration->loop && !data_p->pipewireConfiguration->context && !data_p->pipewireConfiguration->core && !data_p->pipewireConfiguration->stream);
#endif // LIBPIPEWIRE_SUPPORT

  Stream_MediaFramework_ALSA_Tools::freeMixerHandle (data_p->mixerHandle);
  data_p->mixerHandle = NULL;
  data_p->volumeControl = NULL;
#endif // ACE_WIN32 || ACE_WIN64

  gtk_main_quit ();

  // one-shot action
  return G_SOURCE_REMOVE;
}

gboolean
idle_initialize_UI_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_initialize_UI_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->configuration);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  // step1: initialize dialog window(s)
  GtkDialog* dialog_p =
    GTK_DIALOG (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_MAIN_NAME)));
  ACE_ASSERT (dialog_p);
  GtkDialog* about_dialog_p =
    GTK_DIALOG (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_ABOUT_NAME)));
  ACE_ASSERT (about_dialog_p);

  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_CONNECT_NAME)));
  ACE_ASSERT (toggle_button_p);
  bool use_stock = gtk_button_get_use_stock (GTK_BUTTON (toggle_button_p));
  ACE_ASSERT (use_stock);
  //gtk_button_set_label (GTK_BUTTON (toggle_button_p),
  //                      GTK_STOCK_CONNECT);
  //GtkButton* button_p =
  //  GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
  //                                      ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_CUT_NAME)));
  //ACE_ASSERT (button_p);
  //use_stock = gtk_button_get_use_stock (button_p);
  //ACE_ASSERT (use_stock);
  //gtk_button_set_label (button_p,
  //                      GTK_STOCK_CUT);

  GtkSpinButton* spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_CONNECTIONS_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             (gdouble)std::numeric_limits<ACE_UINT32>::max ());
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             (gdouble)std::numeric_limits<ACE_UINT32>::max ());
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATAMESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             (gdouble)std::numeric_limits<ACE_UINT32>::max ());
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             (gdouble)std::numeric_limits<ACE_UINT64>::max ());
  spin_button_p =
      GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_BUFFERSIZE_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_range (spin_button_p,
                             0.0,
                             (gdouble)std::numeric_limits<ACE_UINT32>::max ());
  Net_ConnectionConfigurationsIterator_t iterator_2 =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != data_p->configuration->connectionConfigurations.end ());
//  size_t pdu_size_i =
//    (*iterator_2).second->allocatorConfiguration->defaultBufferSize +
//    (*iterator_2).second->allocatorConfiguration->paddingBytes;
  gtk_spin_button_set_value (spin_button_p,
                             static_cast<double> ((*iterator_2).second->allocatorConfiguration->defaultBufferSize));

  GtkEntry* entry_p =
    GTK_ENTRY (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ENTRY_URL_NAME)));
  ACE_ASSERT (entry_p);
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_3 =
    data_p->configuration->streamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_3 != data_p->configuration->streamConfiguration.end ());
  gchar* text_p =
    Common_UI_GTK_Tools::localeToUTF8 ((*iterator_3).second.second->URL);
  gtk_entry_set_text (entry_p,
                      text_p);
  g_free (text_p); text_p = NULL;

  GtkScale* scale_p =
    GTK_SCALE (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SCALE_VOLUME_NAME)));
  ACE_ASSERT (scale_p);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  struct _GUID GUID_s = GUID_NULL;
  switch ((*iterator_3).second.second->deviceIdentifier.identifierDiscriminator)
  {
    case Stream_Device_Identifier::ID:
    {
      GUID_s =
        Stream_MediaFramework_DirectSound_Tools::waveDeviceIdToDirectSoundGUID ((*iterator_3).second.second->deviceIdentifier.identifier._id,
                                                                                false); // playback
      break;
    }
    case Stream_Device_Identifier::GUID:
    {
      GUID_s = (*iterator_3).second.second->deviceIdentifier.identifier._guid;
      break;
    }
    default:
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("invalid/unknown device identifier discriminator (was: %d), continuing\n"),
                  (*iterator_3).second.second->deviceIdentifier.identifierDiscriminator));
      break;
    }
  } // end SWITCH
  if (unlikely (InlineIsEqualGUID (GUID_s, GUID_NULL)))
  {
    GUID_s = Stream_MediaFramework_DirectSound_Tools::getDefaultDevice (false); // render
    ACE_DEBUG ((LM_WARNING,
                ACE_TEXT ("invalid/unknown audio output device identifier, falling back to: \"%s\"\n"),
                ACE_TEXT (Stream_MediaFramework_DirectSound_Tools::directSoundGUIDToString (GUID_s).c_str ())));
  } // end IF

  data_p->volumeControl =
    //Stream_MediaFramework_DirectSound_Tools::getMasterVolumeControl (GUID_s);
    Stream_MediaFramework_DirectSound_Tools::getSessionVolumeControl (GUID_s,
                                                                      CLSID_ACEStream_MediaFramework_WASAPI_AudioSession_Render); // session GUID
  float volume_level_f = 0.0f;
  HRESULT result_3;
  if (!data_p->volumeControl)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_MediaFramework_DirectSound_Tools::getSessionVolumeControl(\"%s\"), continuing\n"),
                //ACE_TEXT ("failed to Stream_MediaFramework_DirectSound_Tools::getMasterVolumeControl(\"%s\"), continuing\n"),
                ACE_TEXT (Stream_MediaFramework_DirectSound_Tools::directSoundGUIDToString (GUID_s).c_str ())));
    goto continue_2;
  } // end IF
  result_3 =
    //data_p->volumeControl->GetMasterVolumeLevelScalar (&volume_level_f);
    data_p->volumeControl->GetMasterVolume (&volume_level_f);
  ACE_ASSERT (SUCCEEDED (result_3));
  gtk_range_set_value (GTK_RANGE (scale_p),
                       static_cast<gdouble> (volume_level_f) * 100.0);
#else
  if (unlikely ((*iterator_3).second.second->deviceIdentifier.identifier.empty ()))
  {
    (*iterator_3).second.second->deviceIdentifier.identifier =
      ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_ALSA_DEFAULT_DEVICE_PREFIX);
    ACE_DEBUG ((LM_WARNING,
                ACE_TEXT ("invalid/unknown audio output device identifier, falling back to: \"%s\"\n"),
                ACE_TEXT ((*iterator_3).second.second->deviceIdentifier.identifier.c_str ())));
  } // end IF

#if defined (LIBPIPEWIRE_SUPPORT)
  ACE_ASSERT (!data_p->pipewireConfiguration->loop);
  data_p->pipewireConfiguration->loop =
    pw_thread_loop_new (ACE_TEXT_ALWAYS_CHAR ("urlstreamload-thread-loop"),
                        NULL);
  ACE_ASSERT (data_p->pipewireConfiguration->loop);
  int result_3 = pw_thread_loop_start (data_p->pipewireConfiguration->loop);
  ACE_ASSERT (result_3 >= 0);
  pw_thread_loop_lock (data_p->pipewireConfiguration->loop);
  struct Stream_MediaFramework_ALSA_MediaType media_type_s;
  media_type_s.format = SND_PCM_FORMAT_FLOAT;
  if (!Stream_MediaFramework_Pipewire_Tools::getVolumeControl (media_type_s,
                                                               data_p->pipewireConfiguration->loop,
                                                               data_p->pipewireConfiguration->context,
                                                               data_p->pipewireConfiguration->core,
                                                               data_p->pipewireConfiguration->stream))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_MediaFramework_Pipewire_Tools::getVolumeControl(), continuing\n")));
  } // end IF
  pw_thread_loop_unlock (data_p->pipewireConfiguration->loop);
  ACE_ASSERT (data_p->pipewireConfiguration->loop && data_p->pipewireConfiguration->context && data_p->pipewireConfiguration->core && data_p->pipewireConfiguration->stream);
#endif // LIBPIPEWIRE_SUPPORT

  long min_level_i, current_level_i;
  if (!Stream_MediaFramework_ALSA_Tools::getVolumeControl ((*iterator_3).second.second->deviceIdentifier.identifier,
                                                           ACE_TEXT_ALWAYS_CHAR (STREAM_LIB_ALSA_PLAYBACK_DEFAULT_SELEM_VOLUME_NAME),
                                                           false, // playback
                                                           min_level_i,
                                                           data_p->maxVolumeLevel,
                                                           current_level_i,
                                                           data_p->mixerHandle,
                                                           data_p->volumeControl))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to Stream_MediaFramework_ALSA_Tools::getVolumeControl(\"%s\",\"%s\"), continuing\n"),
                ACE_TEXT ((*iterator_3).second.second->deviceIdentifier.identifier.c_str ()),
                ACE_TEXT (STREAM_LIB_ALSA_PLAYBACK_DEFAULT_SELEM_VOLUME_NAME)));
    goto continue_2;
  } // end IF
  ACE_ASSERT (data_p->mixerHandle && data_p->volumeControl);

  gtk_scale_set_digits (scale_p,
                        0);
  gtk_range_set_range (GTK_RANGE (scale_p),
                       static_cast<gdouble> (min_level_i),
                       static_cast<gdouble> (data_p->maxVolumeLevel));
  gtk_range_set_increments (GTK_RANGE (scale_p),
                            static_cast<gdouble> (1),
                            static_cast<gdouble> (1));
  gtk_range_set_value (GTK_RANGE (scale_p),
                       static_cast<gdouble> (current_level_i));
#endif // ACE_WIN32 || ACE_WIN64
continue_2:

  GtkFileChooserButton* file_chooser_button_p =
    GTK_FILE_CHOOSER_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERBUTTON_SAVE_NAME)));
  ACE_ASSERT (file_chooser_button_p);
  struct _GString* string_p = NULL;
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_2_ =
    data_p->configuration->streamConfiguration_2.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2_ != data_p->configuration->streamConfiguration_2.end ());
  if (!(*iterator_2_).second.second->targetFileName.empty ())
  {
    // *NOTE*: gtk does not complain if the file doesn't exist, but the button
    //         will display "(None)" --> create empty file
    if (!Common_File_Tools::isReadable ((*iterator_2_).second.second->targetFileName))
      if (!Common_File_Tools::create ((*iterator_2_).second.second->targetFileName))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to Common_File_Tools::create(\"%s\"): \"%m\", aborting\n"),
                    ACE_TEXT ((*iterator_2_).second.second->targetFileName.c_str ())));
        return G_SOURCE_REMOVE;
      } // end IF
 
    string_p =
      g_string_new (Common_File_Tools::directory ((*iterator_2_).second.second->targetFileName).c_str ());
    if (!gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (file_chooser_button_p),
                                              string_p->str))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to gtk_file_chooser_set_current_folder(\"%s\"), aborting\n"),
                  ACE_TEXT (string_p->str)));
      g_string_free (string_p, TRUE);
      return G_SOURCE_REMOVE;
    } // end IF
    g_string_free (string_p, TRUE);
  } // end IF
  else
  {
    string_p = g_string_new (Common_File_Tools::getTempDirectory ().c_str ());
    if (!gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (file_chooser_button_p),
                                              string_p->str))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to gtk_file_chooser_set_current_folder(\"%s\"), aborting\n"),
                  ACE_TEXT (string_p->str)));
      g_string_free (string_p, TRUE);
      return G_SOURCE_REMOVE;
    } // end IF
    g_string_free (string_p, TRUE);
  } // end ELSE

  GtkCheckButton* check_button_p =
    GTK_CHECK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_SAVE_NAME)));
  ACE_ASSERT (check_button_p);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check_button_p),
                                !(*iterator_2_).second.second->targetFileName.empty ());

  check_button_p =
    GTK_CHECK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_ASYNCH_NAME)));
  ACE_ASSERT (check_button_p);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check_button_p),
                                (data_p->configuration->dispatchConfiguration.numberOfProactorThreads > 0));
  //check_button_p =
  //  GTK_CHECK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
  //                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_LOOPBACK_NAME)));
  //ACE_ASSERT (check_button_p);
  //gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check_button_p),
  //                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_2).second)->socketConfiguration.address.is_loopback ());

  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_NAME)));
  ACE_ASSERT (drawing_area_p);

  GtkProgressBar* progressbar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progressbar_p);
  gint width, height;
  gtk_widget_get_size_request (GTK_WIDGET (progressbar_p), &width, &height);
  gtk_progress_bar_set_pulse_step (progressbar_p,
                                   1.0 / static_cast<double> (width));

  GtkStatusbar* statusbar_p =
    GTK_STATUSBAR (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_STATUSBAR_NAME)));
  ACE_ASSERT (statusbar_p);
  guint context_id =
    gtk_statusbar_get_context_id (statusbar_p,
                                  ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_STATUSBAR_CONTEXT_DATA));
  data_p->UIState->contextIds.insert (std::make_pair (COMMON_UI_GTK_STATUSCONTEXT_DATA,
                                                      context_id));
  context_id =
    gtk_statusbar_get_context_id (statusbar_p,
                                  ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_STATUSBAR_CONTEXT_INFORMATION));
  data_p->UIState->contextIds.insert (std::make_pair (COMMON_UI_GTK_STATUSCONTEXT_INFORMATION,
                                                      context_id));

  // step5: initialize updates
  guint event_source_id = 0;
  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, data_p->UIState->lock, G_SOURCE_REMOVE);
    //// schedule asynchronous updates of the log view
    //event_source_id = g_timeout_add_seconds (1,
    //                                         idle_update_log_display_cb,
    //                                         data_p);
    //if (event_source_id > 0)
    //  data_p->eventSourceIds.insert (event_source_id);
    //else
    //{
    //  ACE_DEBUG ((LM_ERROR,
    //              ACE_TEXT ("failed to g_timeout_add_seconds(): \"%m\", aborting\n")));
    //  return G_SOURCE_REMOVE;
    //} // end ELSE

    // schedule asynchronous updates of the info view
    event_source_id =
      g_timeout_add (COMMON_UI_REFRESH_DEFAULT_WIDGET_MS,
                     idle_update_info_display_cb,
                     data_p);
    if (event_source_id > 0)
      data_p->UIState->eventSourceIds.insert (event_source_id);
    else
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to g_timeout_add(): \"%m\", aborting\n")));
      return G_SOURCE_REMOVE;
    } // end ELSE
  } // end lock scope

  // step6: disable some functions ?
  //ACE_ASSERT (button_p);
  //gtk_widget_set_sensitive (GTK_WIDGET (button_p), FALSE);

  // step2: (auto-)connect signals/slots
  gtk_builder_connect_signals ((*iterator).second.second,
                               data_p);

  // step6a: connect custom signals
  gulong result = g_signal_connect (G_OBJECT (dialog_p),
                                    ACE_TEXT_ALWAYS_CHAR ("destroy"),
                                    G_CALLBACK (button_quit_clicked_cb),
                                    data_p);
//                   G_CALLBACK(gtk_widget_destroyed),
//                   &main_dialog_p,
  ACE_ASSERT (result);
//  result = g_signal_connect (G_OBJECT (dialog_p),
//                    ACE_TEXT_ALWAYS_CHAR ("delete-event"),
//                    G_CALLBACK (delete_event_cb),
//                    NULL);
  result = g_signal_connect (dialog_p,
                             ACE_TEXT_ALWAYS_CHAR ("destroy"),
                             G_CALLBACK (gtk_widget_destroyed),
                             NULL);
  ACE_ASSERT (result);
  result = g_signal_connect_swapped (G_OBJECT (about_dialog_p),
                                     ACE_TEXT_ALWAYS_CHAR ("response"),
                                     G_CALLBACK (gtk_widget_hide),
                                     about_dialog_p);
  ACE_ASSERT (result);

  //-------------------------------------

  //   // step8: use correct screen
  //   if (parentWidget_in)
  //     gtk_window_set_screen (GTK_WINDOW (dialog_p),
  //                            gtk_widget_get_screen (const_cast<GtkWidget*> (//parentWidget_in)));

  // step9: draw main dialog
  gtk_widget_show_all (GTK_WIDGET (dialog_p));

  GdkWindow* window_p = gtk_widget_get_window (GTK_WIDGET (drawing_area_p));
  ACE_ASSERT (window_p);
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_4a =
    data_p->configuration->streamConfiguration_2.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_4a != data_p->configuration->streamConfiguration_2.end ());
  (*iterator_4a).second.second->window = window_p;

  GtkAllocation allocation_s;
  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_p),
                             &allocation_s);
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_2b =
    data_p->configuration->streamConfiguration_2.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING));
  ACE_ASSERT (iterator_2b != data_p->configuration->streamConfiguration_2.end ());
  (*iterator_2b).second.second->outputFormat.video.resolution =
#if defined (ACE_WIN32) || defined (ACE_WIN32)
    { static_cast<LONG> (allocation_s.width), static_cast<LONG> (allocation_s.height) };
#else
    { static_cast<unsigned int> (allocation_s.width), static_cast<unsigned int> (allocation_s.height) };
#endif // ACE_WIN32 || ACE_WIN64

  return G_SOURCE_REMOVE;
}

gboolean
idle_loaded_segments_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_loaded_segments_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  ACE_ASSERT (data_p->configuration);
  Net_ConnectionConfigurationsIterator_t iterator_1b =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1b")); // --> video
  ACE_ASSERT (iterator_1b != data_p->configuration->connectionConfigurations.end ());
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1b_ =
    data_p->configuration->streamConfiguration_1b.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1b_ != data_p->configuration->streamConfiguration_1b.end ());
  Test_I_ConnectionManager_t::INTERFACE_T* iconnection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (iconnection_manager_p);
  ACE_ASSERT (data_p->videoHandle != ACE_INVALID_HANDLE);

  data_p->closeAfterVideoPreamble = true;
  data_p->configuration->parserConfiguration_1b.multiBody = false;

  Test_I_ConnectionManager_t::ICONNECTION_T* iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->videoHandle));
#else
    iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->videoHandle));
#endif // ACE_WIN32 || ACE_WIN64
  if (iconnection_p)
  {
    iconnection_p->abort ();
    iconnection_p->decrease (); iconnection_p = NULL;
  } // end IF
  data_p->videoHandle = ACE_INVALID_HANDLE;

  ACE_ASSERT (!data_p->videoSegments.empty ());

  data_p->videoSegmentIterator = data_p->videoSegments.begin ();

  Test_I_TCPConnector_t connector;
#if defined (SSL_SUPPORT)
  Test_I_SSLConnector_t ssl_connector;
#endif // SSL_SUPPORT
  Test_I_AsynchTCPConnector_t asynch_connector;

  (*iterator_1b_).second.second->URL = (*data_p->videoSegmentIterator).URL;

  ACE_INET_Addr host_address;
  std::string hostname_string, URI_string;
  bool use_SSL_b = false;
  if (!HTTP_Tools::parseURL ((*data_p->videoSegmentIterator).URL,
                             host_address,
                             hostname_string,
                             URI_string,
                             use_SSL_b))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to HTTP_Tools::parseURL(\"%s\"), aborting\n"),
                ACE_TEXT ((*data_p->videoSegmentIterator).URL.c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF

  std::string hostname_string_temp = hostname_string;
  std::string::size_type position =
    hostname_string_temp.find_last_of (':', std::string::npos);
  if (position == std::string::npos)
  {
    hostname_string_temp += ':';
    std::ostringstream converter;
    converter << (use_SSL_b ? HTTPS_DEFAULT_SERVER_PORT
                            : HTTP_DEFAULT_SERVER_PORT);
    hostname_string_temp += converter.str ();
  } // end IF

  static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.hostname =
    hostname_string;
  int result =
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                           AF_INET);
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (hostname_string_temp.c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF
  static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.useLoopBackDevice =
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address.is_loopback ();

  struct Net_UserData user_data_s;
  if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
  {
#if defined (SSL_SUPPORT)
    if (use_SSL_b)
      data_p->videoHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                              user_data_s,
                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                              true,
                                                              true,
                                                              0);
    else
#endif // SSL_SUPPORT
      data_p->videoHandle = Net_Client_Common_Tools::connect (connector,
                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                              user_data_s,
                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                              true,
                                                              true,
                                                              0);
  } // end IF
  else
  {
#if defined (SSL_SUPPORT)
    // *TODO*: add SSL support to the proactor framework
    ACE_ASSERT (!use_SSL_b);
#endif // SSL_SUPPORT
    data_p->videoHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                            *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                            user_data_s,
                                                            static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                            true,
                                                            true,
                                                            0);
  } // end ELSE
  if (data_p->videoHandle == ACE_INVALID_HANDLE)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to connect to %s, aborting\n"),
                ACE_TEXT (Net_Common_Tools::IPAddressToString (static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address).c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF

  return G_SOURCE_REMOVE;
} // idle_loaded_segments_cb

gboolean
idle_received_video_preamble_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_received_video_preamble_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  Test_I_ConnectionManager_t::INTERFACE_T* iconnection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (iconnection_manager_p);
  //ACE_ASSERT (data_p->videoHandle != ACE_INVALID_HANDLE);

  data_p->loadNextSegment = true;

  Test_I_ConnectionManager_t::ICONNECTION_T* iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->videoHandle));
#else
    iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->videoHandle));
#endif // ACE_WIN32 || ACE_WIN64
  if (iconnection_p)
  {
    iconnection_p->abort ();
    iconnection_p->decrease (); iconnection_p = NULL;
  } // end IF
  data_p->videoHandle = ACE_INVALID_HANDLE;

  return G_SOURCE_REMOVE;
}

gboolean
idle_load_next_segment_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_load_next_segment_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  if (data_p->videoSegmentIterator == data_p->videoSegments.end ())
    return G_SOURCE_REMOVE;
  ++data_p->videoSegmentIterator;
  if (data_p->videoSegmentIterator == data_p->videoSegments.end ())
    return G_SOURCE_REMOVE;
  ACE_ASSERT (data_p->configuration);
  Net_ConnectionConfigurationsIterator_t iterator_1b =
    data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1b")); // --> video
  ACE_ASSERT (iterator_1b != data_p->configuration->connectionConfigurations.end ());
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1b_ =
    data_p->configuration->streamConfiguration_1b.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_1b_ != data_p->configuration->streamConfiguration_1b.end ());
  Test_I_ConnectionManager_t::INTERFACE_T* iconnection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (iconnection_manager_p);
  //ACE_ASSERT (data_p->videoHandle != ACE_INVALID_HANDLE);

  Test_I_ConnectionManager_t::ICONNECTION_T* iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->videoHandle));
#else
    iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->videoHandle));
#endif // ACE_WIN32 || ACE_WIN64
  if (iconnection_p)
  {
    iconnection_p->abort ();
    iconnection_p->decrease (); iconnection_p = NULL;
  } // end IF
  data_p->videoHandle = ACE_INVALID_HANDLE;

  Test_I_TCPConnector_t connector;
#if defined (SSL_SUPPORT)
  Test_I_SSLConnector_t ssl_connector;
#endif // SSL_SUPPORT
  Test_I_AsynchTCPConnector_t asynch_connector;

  (*iterator_1b_).second.second->URL = (*data_p->videoSegmentIterator).URL;

  ACE_INET_Addr host_address;
  std::string hostname_string, URI_string;
  bool use_SSL_b = false;
  if (!HTTP_Tools::parseURL ((*data_p->videoSegmentIterator).URL,
                             host_address,
                             hostname_string,
                             URI_string,
                             use_SSL_b))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to HTTP_Tools::parseURL(\"%s\"), aborting\n"),
                ACE_TEXT ((*data_p->videoSegmentIterator).URL.c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF

  std::string hostname_string_temp = hostname_string;
  std::string::size_type position =
    hostname_string_temp.find_last_of (':', std::string::npos);
  if (position == std::string::npos)
  {
    hostname_string_temp += ':';
    std::ostringstream converter;
    converter << (use_SSL_b ? HTTPS_DEFAULT_SERVER_PORT
                            : HTTP_DEFAULT_SERVER_PORT);
    hostname_string_temp += converter.str ();
  } // end IF

  static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.hostname =
    hostname_string;
  int result =
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                           AF_INET);
  if (result == -1)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (hostname_string_temp.c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF
  static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.useLoopBackDevice =
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address.is_loopback ();

  struct Net_UserData user_data_s;
  if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
  {
#if defined (SSL_SUPPORT)
    if (use_SSL_b)
      data_p->videoHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                              user_data_s,
                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                              true,
                                                              true,
                                                              0);
    else
#endif // SSL_SUPPORT
      data_p->videoHandle = Net_Client_Common_Tools::connect (connector,
                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                              user_data_s,
                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                              true,
                                                              true,
                                                              0);
  } // end IF
  else
  {
#if defined (SSL_SUPPORT)
    // *TODO*: add SSL support to the proactor framework
    ACE_ASSERT (!use_SSL_b);
#endif // SSL_SUPPORT
    data_p->videoHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                            *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                            user_data_s,
                                                            static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                            true,
                                                            true,
                                                            0);
  } // end ELSE
  if (data_p->videoHandle == ACE_INVALID_HANDLE)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to connect to %s, aborting\n"),
                ACE_TEXT (Net_Common_Tools::IPAddressToString (static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address).c_str ())));
    return G_SOURCE_REMOVE;
  } // end IF

  return G_SOURCE_REMOVE;
} // idle_load_next_segment_cb

gboolean
idle_reset_UI_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_reset_UI_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  GtkSpinButton* spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_CONNECTIONS_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_value (spin_button_p, 0.0);
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_value (spin_button_p, 0.0);
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATAMESSAGES_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_value (spin_button_p, 0.0);
  spin_button_p =
    GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
  ACE_ASSERT (spin_button_p);
  gtk_spin_button_set_value (spin_button_p, 0.0);

  GtkProgressBar* progress_bar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progress_bar_p);
  gtk_progress_bar_set_text (progress_bar_p,
                             ACE_TEXT_ALWAYS_CHAR (""));
#if GTK_CHECK_VERSION (3,0,0)
  gtk_progress_bar_set_show_text (progress_bar_p, FALSE);
#else
  gtk_progress_set_show_text (GTK_PROGRESS (progress_bar_p), FALSE);
#endif // GTK_CHECK_VERSION (3,0,0) 

  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, data_p->UIState->lock, G_SOURCE_REMOVE);
    data_p->progressData.transferred = 0;
  } // end lock scope

  return G_SOURCE_REMOVE;
}

gboolean
idle_start_session_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_start_session_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  return G_SOURCE_REMOVE;
} // idle_start_session_cb

gboolean
idle_end_session_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_end_session_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_CONNECT_NAME)));
  ACE_ASSERT (toggle_button_p);
  gtk_button_set_label (GTK_BUTTON (toggle_button_p),
                        GTK_STOCK_CONNECT);
  un_toggling_connect = true;
  gtk_toggle_button_toggled (toggle_button_p);
  //GtkBox* box_p =
  //  GTK_BOX (gtk_builder_get_object ((*iterator).second.second,
  //                                   ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_VBOX_CONFIGURATION_NAME)));
  //ACE_ASSERT (box_p);
  //gtk_widget_set_sensitive (GTK_WIDGET (box_p),
  //                          TRUE);
  GtkFrame* frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_CONFIGURATION_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
                            TRUE);
  frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_SAVE_NAME)));
  ACE_ASSERT (frame_p);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
                            TRUE);

  // stop progress reporting
  //GtkSpinner* spinner_p =
  //  GTK_SPINNER (gtk_builder_get_object ((*iterator).second.second,
  //                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINNER_NAME)));
  //ACE_ASSERT (spinner_p);
  //gtk_spinner_stop (spinner_p);
  //gtk_widget_set_sensitive (GTK_WIDGET (spinner_p), FALSE);

  //ACE_ASSERT (data_p->progressData.eventSourceId);
  //{ ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, data_p->UIState->lock, G_SOURCE_REMOVE);
  //  if (!g_source_remove (data_p->progressData.eventSourceId))
  //    ACE_DEBUG ((LM_ERROR,
  //                ACE_TEXT ("failed to g_source_remove(%u), continuing\n"),
  //                data_p->progressData.eventSourceId));
  //  data_p->UIState->eventSourceIds.erase (data_p->progressData.eventSourceId);
  //  data_p->progressData.eventSourceId = 0;
  //} // end lock scope
  //GtkProgressBar* progress_bar_p =
  //  GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
  //                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  //ACE_ASSERT (progress_bar_p);
  //// *NOTE*: this disables "activity mode" (in Gtk2)
  //gtk_progress_bar_set_fraction (progress_bar_p, 0.0);
  //gtk_widget_set_sensitive (GTK_WIDGET (progress_bar_p), FALSE);
  //gtk_progress_bar_set_show_text (progress_bar_p, FALSE);

  return G_SOURCE_REMOVE;
} // idle_end_session_cb

gboolean
idle_update_progress_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_update_progress_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_ProgressData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_ProgressData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->state);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->state->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->state->builders.end ());
  GtkProgressBar* progress_bar_p =
    GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
  ACE_ASSERT (progress_bar_p);

  char buffer_a[BUFSIZ];
  ACE_OS::memset (buffer_a, 0, sizeof (char[BUFSIZ]));
  int result;
  float speed;

  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, data_p->state->lock, G_SOURCE_CONTINUE);
    speed = data_p->statistic.bytesPerSecond;
    speed += data_p->statistic_1b.bytesPerSecond;
  } // end lock scope
  std::string magnitude_string = ACE_TEXT_ALWAYS_CHAR ("byte(s)/s");
  if (speed)
  {
    if (speed >= 1024.0F)
    {
      speed /= 1024.0F;
      magnitude_string = ACE_TEXT_ALWAYS_CHAR ("kbyte(s)/s");
    } // end IF
    if (speed >= 1024.0F)
    {
      speed /= 1024.0F;
      magnitude_string = ACE_TEXT_ALWAYS_CHAR ("mbyte(s)/s");
    } // end IF
    result = ACE_OS::sprintf (buffer_a, ACE_TEXT_ALWAYS_CHAR ("%.2f %s"),
                              speed, magnitude_string.c_str ());
    if (result < 0)
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_OS::sprintf(): \"%m\", continuing\n")));
  } // end IF
  gtk_progress_bar_pulse (progress_bar_p);
  gtk_progress_bar_set_text (progress_bar_p,
                             buffer_a);

  // --> reschedule
  return G_SOURCE_CONTINUE;
}

gboolean
idle_update_info_display_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_update_info_display_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  GtkSpinButton* spin_button_p = NULL;
  bool is_session_message = false;
  enum Common_UI_EventType* event_p = NULL;
  int result = -1;
  enum Common_UI_EventType event_e = COMMON_UI_EVENT_INVALID;

  { ACE_GUARD_RETURN (ACE_SYNCH_MUTEX, aGuard, data_p->UIState->lock, G_SOURCE_REMOVE);
    for (Common_UI_Events_t::ITERATOR iterator_2 (data_p->UIState->eventStack);
         iterator_2.next (event_p);
         iterator_2.advance ())
    { ACE_ASSERT (event_p);
      switch (*event_p)
      {
        case COMMON_UI_EVENT_CONNECT:
        case COMMON_UI_EVENT_DISCONNECT:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_CONNECTIONS_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_spin (spin_button_p,
                                ((*event_p == COMMON_UI_EVENT_CONNECT) ? GTK_SPIN_STEP_FORWARD
                                                                       : GTK_SPIN_STEP_BACKWARD),
                                1.0);

          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);

          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_STARTED:
        {
          spin_button_p =
              GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);
          spin_button_p =
              GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATAMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);
          spin_button_p =
              GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p, 0.0);

          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);

          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_DATA:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATA_NAME)));
          ACE_ASSERT (spin_button_p);
          gtk_spin_button_set_value (spin_button_p,
                                     static_cast<gdouble> (data_p->progressData.transferred));

          spin_button_p =
              GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_DATAMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);

          break;
        }
        case COMMON_UI_EVENT_FINISHED:
        case COMMON_UI_EVENT_ABORT:
        case COMMON_UI_EVENT_STEP:
        case COMMON_UI_EVENT_RESIZE:
        {
          spin_button_p =
            GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                     ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);

          is_session_message = true;
          break;
        }
        case COMMON_UI_EVENT_STATISTIC:
        {
          spin_button_p =
              GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_SESSIONMESSAGES_NAME)));
          ACE_ASSERT (spin_button_p);

          is_session_message = true;
          break;
        }
        default:
        {
          ACE_DEBUG ((LM_ERROR,
                      ACE_TEXT ("invalid/unknown event type (was: %d), continuing\n"),
                      *event_p));
          break;
        }
      } // end SWITCH
      ACE_UNUSED_ARG (is_session_message);
      gtk_spin_button_spin (spin_button_p,
                            GTK_SPIN_STEP_FORWARD,
                            1.0);
      event_p = NULL;
    } // end FOR

    // clean up
    while (!data_p->UIState->eventStack.is_empty ())
    {
      result = data_p->UIState->eventStack.pop (event_e);
      if (result == -1)
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to ACE_Unbounded_Stack::pop(): \"%m\", continuing\n")));
    } // end WHILE
  } // end lock scope

#if defined (ACE_WIN32) || defined (ACE_WIN64)
#else
  if (!data_p->mixerHandle)
    return G_SOURCE_CONTINUE;
  snd_mixer_handle_events (data_p->mixerHandle);
#endif // ACE_WIN32 || ACE_WIN64

  return G_SOURCE_CONTINUE;
}

gboolean
idle_update_video_display_cb (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::idle_update_video_display_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_NAME)));
  ACE_ASSERT (drawing_area_p);
  GtkDrawingArea* drawing_area_2 =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)));
  ACE_ASSERT (drawing_area_2);
  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_FULLSCREEN_NAME)));
  ACE_ASSERT (toggle_button_p);
  GdkWindow* window_p =
    gtk_widget_get_window (GTK_WIDGET ((gtk_toggle_button_get_active (toggle_button_p) ? drawing_area_2
                                                                                       : drawing_area_p)));
  ACE_ASSERT (window_p);

  gdk_window_invalidate_rect (window_p,
                              NULL,
                              FALSE);

  return G_SOURCE_CONTINUE;
}

/////////////////////////////////////////

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
gint
button_load_clicked_cb (GtkWidget* widget_in,
                        gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::button_load_clicked_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  // clear format comboboxes
  GtkListStore* list_store_p =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_FORMAT_AUDIO_NAME)));
  ACE_ASSERT (list_store_p);
  GtkListStore* list_store_2 =
    GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                            ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_FORMAT_VIDEO_NAME)));
  ACE_ASSERT (list_store_2);
  gtk_list_store_clear (list_store_p);
  gtk_list_store_clear (list_store_2);

  // retrieve stream URL
  GtkEntry* entry_p =
    GTK_ENTRY (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_ENTRY_URL_NAME)));
  ACE_ASSERT (entry_p);
  std::string URL_string =
    Common_UI_GTK_Tools::UTF8ToLocale (gtk_entry_get_text (entry_p), -1);
  
  // retrieve title/formats/URLs
  std::string json_string = executeYtdl (URL_string);
#if defined (RAPIDJSON_SUPPORT)
  if (data_p->formats.Parse (json_string.c_str ()).HasParseError ())
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to parse JSON: %d, returning\n"),
                data_p->formats.GetParseError ()));
    return FALSE;
  } // end IF

  ACE_ASSERT (data_p->formats.HasMember (ACE_TEXT_ALWAYS_CHAR ("title")));
  const rapidjson::Value& title_value_r =
    data_p->formats[ACE_TEXT_ALWAYS_CHAR ("title")];
  ACE_ASSERT (title_value_r.IsString ());
  data_p->title = title_value_r.GetString ();
#endif // RAPIDJSON_SUPPORT

  // populate comboboxes with formats
  GtkTreeIter iterator_2;
  GtkListStore* list_store_3 = NULL;
  std::string acodec_string, vcodec_string, value_string, format_string;
  bool is_audio_b;
  Common_Image_Resolution_t resolution_s;
  ACE_UINT32 channels_i, sample_rate_i, fps_i;
  enum AVCodecID codec_id_e = AV_CODEC_ID_NONE;
  std::string container_string, input_format_string, protocol_string;

#if defined (RAPIDJSON_SUPPORT)
  const rapidjson::Value* formats_value_p =
    data_p->formats.HasMember (ACE_TEXT_ALWAYS_CHAR ("requested_formats")) ? &data_p->formats[ACE_TEXT_ALWAYS_CHAR ("requested_formats")]
                                                                           : &data_p->formats;
  if (!formats_value_p->IsArray ())
  {
    rapidjson::Value::ConstMemberIterator iterator =
      formats_value_p->FindMember (ACE_TEXT_ALWAYS_CHAR ("acodec"));
    acodec_string.clear ();
    ACE_ASSERT (iterator != formats_value_p->MemberEnd ());
    acodec_string = iterator->value.GetString ();
    iterator = formats_value_p->FindMember (ACE_TEXT_ALWAYS_CHAR ("vcodec"));
    vcodec_string.clear ();
    ACE_ASSERT (iterator != formats_value_p->MemberEnd ());
    vcodec_string = iterator->value.GetString ();

    container_string.clear ();
    protocol_string.clear ();
    iterator = formats_value_p->FindMember (ACE_TEXT_ALWAYS_CHAR ("container"));
    if (iterator != formats_value_p->MemberEnd ())
      container_string = iterator->value.GetString ();
    else
    {
      iterator = formats_value_p->FindMember (ACE_TEXT_ALWAYS_CHAR ("ext"));
      ACE_ASSERT (iterator != formats_value_p->MemberEnd ());
      container_string = iterator->value.GetString ();
    } // end ELSE

    iterator = formats_value_p->FindMember (ACE_TEXT_ALWAYS_CHAR ("protocol"));
    if (iterator != formats_value_p->MemberEnd ())
      protocol_string = iterator->value.GetString ();

    sample_rate_i =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("asr")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("asr")).GetUint ()
                                                                : 0;
    channels_i =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("audio_channels")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("audio_channels")).GetUint ()
                                                                           : 0;

    if (Common_String_Tools::startswith (acodec_string, ACE_TEXT_ALWAYS_CHAR ("opus")))
      codec_id_e = AV_CODEC_ID_OPUS;
    else if (Common_String_Tools::startswith (acodec_string, ACE_TEXT_ALWAYS_CHAR ("mp4a")))
      codec_id_e = AV_CODEC_ID_AAC;
    else
    { ACE_ASSERT (false); // *TODO*
      codec_id_e = AV_CODEC_ID_NONE;
    } // end ELSE

    if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("webm")))
      input_format_string = ACE_TEXT_ALWAYS_CHAR ("webm");
    else if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("m4a")))
      input_format_string = ACE_TEXT_ALWAYS_CHAR ("mov");
    else if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("mp4")))
      input_format_string = ACE_TEXT_ALWAYS_CHAR ("mp4");
    else
    { ACE_ASSERT (false); // *TODO*
      input_format_string.clear ();
    } // end ELSE

    format_string = acodec_string;
    value_string =
      (channels_i >= 2 ? (channels_i == 2 ? ACE_TEXT_ALWAYS_CHAR ("Stereo")
                                          : std::to_string (channels_i) + ACE_TEXT_ALWAYS_CHAR (" channels"))
                        : ACE_TEXT_ALWAYS_CHAR ("Mono"));

    format_string +=
      ACE_TEXT_ALWAYS_CHAR (" (") + value_string +
      ACE_TEXT_ALWAYS_CHAR (" @ ") + std::to_string (sample_rate_i) +
      ACE_TEXT_ALWAYS_CHAR (")");

    gtk_list_store_append (list_store_p, &iterator_2);
    gtk_list_store_set (list_store_p, &iterator_2,
                        0, format_string.c_str (),
                        1, -1,
                        2, channels_i,
                        3, sample_rate_i,
                        4, codec_id_e,
                        5, input_format_string.c_str (),
                        6, protocol_string.c_str (),
                        -1);

#if defined (ACE_WIN32) || defined (ACE_WIN64)
    resolution_s.cx =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("width")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("width")).GetUint ()
                                                                  : 0;
    resolution_s.cy =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("height")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("height")).GetUint ()
                                                                   : 0;
#else
    resolution_s.width =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("width")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("width")).GetUint ()
                                                                  : 0;
    resolution_s.height =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("height")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("height")).GetUint ()
                                                                   : 0;
#endif // ACE_WIN32 || ACE_WIN64
    if (formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("fps")))
    {
      const rapidjson::Value& value_r = formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("fps"));
      ACE_ASSERT (value_r.IsNumber ());
      fps_i = (value_r.IsDouble () ? static_cast<ACE_UINT32> (value_r.GetDouble ())
                                    : value_r.GetUint ());
    } // end IF
    else
      fps_i = 0;

    if (Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("av1")) ||
        Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("av01")))
      codec_id_e = AV_CODEC_ID_AV1;
    else if (Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("avc1")))
      codec_id_e = AV_CODEC_ID_H264;
    else if (Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("vp09")))
      codec_id_e = AV_CODEC_ID_VP9;
    else
    { ACE_ASSERT (false); // *TODO*
      codec_id_e = AV_CODEC_ID_NONE;
    } // end ELSE

    if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("mp4")))
      input_format_string = ACE_TEXT_ALWAYS_CHAR ("mp4");
    else if ((codec_id_e == AV_CODEC_ID_VP9) && container_string.empty ()) // VP9-in-MP4: 616
      input_format_string = ACE_TEXT_ALWAYS_CHAR ("mp4");
    else
    { ACE_ASSERT (false); // *TODO*
      input_format_string.clear ();
    } // end ELSE

    format_string = vcodec_string;
    value_string =
      formats_value_p->HasMember (ACE_TEXT_ALWAYS_CHAR ("resolution")) ? formats_value_p->operator[] (ACE_TEXT_ALWAYS_CHAR ("resolution")).GetString ()
                                                                       : ACE_TEXT_ALWAYS_CHAR ("");

    format_string += ACE_TEXT_ALWAYS_CHAR (" (") + value_string +
                     ACE_TEXT_ALWAYS_CHAR (" @ ") + std::to_string (fps_i) +
                     ACE_TEXT_ALWAYS_CHAR (")");

    gtk_list_store_append (list_store_2, &iterator_2);
    gtk_list_store_set (list_store_2, &iterator_2,
                        0, format_string.c_str (),
                        1, -1,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
                        2, resolution_s.cx,
                        3, resolution_s.cy,
#else
                        2, resolution_s.width,
                        3, resolution_s.height,
#endif // ACE_WIN32 || ACE_WIN64
                        4, fps_i,
                        5, codec_id_e,
                        6, input_format_string.c_str (),
                        7, protocol_string.c_str (),
                        -1);

    goto continue_;
  } // end IF

  for (rapidjson::SizeType i = 0;
       i < formats_value_p->Size ();
       ++i)
  {
    const rapidjson::Value& format_value_r = formats_value_p->operator[] (i);
    if (!format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("acodec")) &&
        !format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("vcodec")))
      continue;
    rapidjson::Value::ConstMemberIterator iterator =
      format_value_r.FindMember (ACE_TEXT_ALWAYS_CHAR ("acodec"));
    acodec_string.clear ();
    if (iterator != format_value_r.MemberEnd ())
      acodec_string = iterator->value.GetString ();
    iterator = format_value_r.FindMember (ACE_TEXT_ALWAYS_CHAR ("vcodec"));
    vcodec_string.clear ();
    if (iterator != format_value_r.MemberEnd ())
      vcodec_string = iterator->value.GetString ();
    is_audio_b =
      (!acodec_string.empty () && acodec_string != ACE_TEXT_ALWAYS_CHAR ("none"));

    container_string.clear ();
    protocol_string.clear ();
    iterator = format_value_r.FindMember (ACE_TEXT_ALWAYS_CHAR ("container"));
    if (iterator != format_value_r.MemberEnd ())
      container_string = iterator->value.GetString ();
    else
    {
      iterator = format_value_r.FindMember (ACE_TEXT_ALWAYS_CHAR ("protocol"));
      ACE_ASSERT (iterator != format_value_r.MemberEnd ());
      protocol_string = iterator->value.GetString ();
    } // end ELSE

    if (is_audio_b)
    {
      sample_rate_i =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("asr")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("asr")].GetUint ()
                                                                : 0;
      channels_i =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("audio_channels")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("audio_channels")].GetUint ()
                                                                           : 0;

      if (Common_String_Tools::startswith (acodec_string, ACE_TEXT_ALWAYS_CHAR ("opus")))
        codec_id_e = AV_CODEC_ID_OPUS;
      else if (Common_String_Tools::startswith (acodec_string, ACE_TEXT_ALWAYS_CHAR ("mp4a")))
        codec_id_e = AV_CODEC_ID_AAC;
      else
      { ACE_ASSERT (false); // *TODO*
        codec_id_e = AV_CODEC_ID_NONE;
      } // end ELSE

      if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("webm")))
        input_format_string = ACE_TEXT_ALWAYS_CHAR ("webm");
      else if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("m4a")))
        input_format_string = ACE_TEXT_ALWAYS_CHAR ("mov");
      else
      { ACE_ASSERT (false); // *TODO*
        input_format_string.clear ();
      } // end ELSE
    } // end IF
    else
    {
#if defined (ACE_WIN32) || defined (ACE_WIN64)
      resolution_s.cx =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("width")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("width")].GetUint ()
                                                                  : 0;
      resolution_s.cy =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("height")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("height")].GetUint ()
                                                                   : 0;
#else
      resolution_s.width =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("width")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("width")].GetUint ()
                                                                    : 0;
      resolution_s.height =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("height")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("height")].GetUint ()
                                                                     : 0;
#endif // ACE_WIN32 || ACE_WIN64
      if (format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("fps")))
      {
        const rapidjson::Value& value_r = format_value_r[ACE_TEXT_ALWAYS_CHAR ("fps")];
        ACE_ASSERT (value_r.IsNumber ());
        fps_i = (value_r.IsDouble () ? static_cast<ACE_UINT32> (value_r.GetDouble ())
                                     : value_r.GetUint ());
      } // end IF
      else
        fps_i = 0;

      if (Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("av1")) ||
          Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("av01")))
        codec_id_e = AV_CODEC_ID_AV1;
      else if (Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("avc1")))
        codec_id_e = AV_CODEC_ID_H264;
      else if (Common_String_Tools::startswith (vcodec_string, ACE_TEXT_ALWAYS_CHAR ("vp09")))
        codec_id_e = AV_CODEC_ID_VP9;
      else
      { ACE_ASSERT (false); // *TODO*
        codec_id_e = AV_CODEC_ID_NONE;
      } // end ELSE

      if (Common_String_Tools::startswith (container_string, ACE_TEXT_ALWAYS_CHAR ("mp4")))
        input_format_string = ACE_TEXT_ALWAYS_CHAR ("mp4");
      else if ((codec_id_e == AV_CODEC_ID_VP9) && container_string.empty ()) // VP9-in-MP4: 616
        input_format_string = ACE_TEXT_ALWAYS_CHAR ("mp4");
      else
      { ACE_ASSERT (false); // *TODO*
        input_format_string.clear ();
      } // end ELSE
    } // end ELSE

    format_string.clear ();
    format_string = (is_audio_b ? acodec_string : vcodec_string);
    if (is_audio_b)
    {
      value_string =
        (channels_i >= 2 ? (channels_i == 2 ? ACE_TEXT_ALWAYS_CHAR ("Stereo")
                                            : std::to_string (channels_i) + ACE_TEXT_ALWAYS_CHAR (" channels"))
                         : ACE_TEXT_ALWAYS_CHAR ("Mono"));

      format_string +=
        ACE_TEXT_ALWAYS_CHAR (" (") + value_string +
        ACE_TEXT_ALWAYS_CHAR (" @ ") + std::to_string (sample_rate_i) +
        ACE_TEXT_ALWAYS_CHAR (")");
    } // end IF
    else
    {
      value_string =
        format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("resolution")) ? format_value_r[ACE_TEXT_ALWAYS_CHAR ("resolution")].GetString ()
                                                                       : ACE_TEXT_ALWAYS_CHAR ("");

      format_string += ACE_TEXT_ALWAYS_CHAR (" (") + value_string +
                       ACE_TEXT_ALWAYS_CHAR (" @ ") + std::to_string (fps_i) +
                       ACE_TEXT_ALWAYS_CHAR (")");
    } // end ELSE
    list_store_3 = (is_audio_b ? list_store_p : list_store_2);
    gtk_list_store_append (list_store_3, &iterator_2);
    if (is_audio_b)
      gtk_list_store_set (list_store_3, &iterator_2,
                          0, format_string.c_str (),
                          1, i,
                          2, channels_i,
                          3, sample_rate_i,
                          4, codec_id_e,
                          5, input_format_string.c_str (),
                          6, protocol_string.c_str (),
                          -1);
    else
      gtk_list_store_set (list_store_3, &iterator_2,
                          0, format_string.c_str (),
                          1, i,
#if defined (ACE_WIN32) || defined (ACE_WIN64)
                          2, resolution_s.cx,
                          3, resolution_s.cy,
#else
                          2, resolution_s.width,
                          3, resolution_s.height,
#endif // ACE_WIN32 || ACE_WIN64
                          4, fps_i,
                          5, codec_id_e,
                          6, input_format_string.c_str (),
                          7, protocol_string.c_str (),
                          -1);
  } // end FOR
#endif // RAPIDJSON_SUPPORT

continue_:
  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_FORMAT_AUDIO_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkTreeModel* tree_model_p = gtk_combo_box_get_model (combo_box_p);
  ACE_ASSERT (tree_model_p);
  gint count = gtk_tree_model_iter_n_children (tree_model_p, NULL);
  if (count == 1)
    gtk_combo_box_set_active (combo_box_p, 0);
  combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_FORMAT_VIDEO_NAME)));
  ACE_ASSERT (combo_box_p);
  tree_model_p = gtk_combo_box_get_model (combo_box_p);
  ACE_ASSERT (tree_model_p);
  count = gtk_tree_model_iter_n_children (tree_model_p, NULL);
  if (count == 1)
    gtk_combo_box_set_active (combo_box_p, 0);

  return FALSE;
} // button_load_clicked_cb
  
void
togglebutton_connect_toggled_cb (GtkToggleButton* toggleButton_in,
                                 gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::togglebutton_connect_toggled_cb"));

  if (un_toggling_connect)
  {
    un_toggling_connect = false;
    return;
  } // end IF

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->configuration);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  bool success = false;
  //GtkBox* box_p =
  //  GTK_BOX (gtk_builder_get_object ((*iterator).second.second,
  //                                   ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_VBOX_CONFIGURATION_NAME)));
  //ACE_ASSERT (box_p);
  GtkFrame* frame_p =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_CONFIGURATION_NAME)));
  ACE_ASSERT (frame_p);
  GtkFrame* frame_2 =
    GTK_FRAME (gtk_builder_get_object ((*iterator).second.second,
                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FRAME_SAVE_NAME)));
  ACE_ASSERT (frame_2);
  GtkSpinner* spinner_p = NULL;
  GtkProgressBar* progress_bar_p = NULL;
  Test_I_ConnectionManager_t::INTERFACE_T* iconnection_manager_p =
    TEST_I_CONNECTIONMANAGER_SINGLETON::instance ();
  ACE_ASSERT (iconnection_manager_p);
  Test_I_ConnectionManager_t::ICONNECTION_T* iconnection_p = NULL, *iconnection_2 = NULL;
  bool is_active = gtk_toggle_button_get_active (toggleButton_in);

  if (is_active)
  {
    // --> connect

    // step1: update widgets
    gtk_button_set_label (GTK_BUTTON (toggleButton_in),
                          GTK_STOCK_DISCONNECT);
    //gtk_widget_set_sensitive (GTK_WIDGET (box_p),
    //                          FALSE);
    gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
                              FALSE);
    gtk_widget_set_sensitive (GTK_WIDGET (frame_2),
                              FALSE);

    GtkStatusbar* statusbar_p =
      GTK_STATUSBAR (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_STATUSBAR_NAME)));
    ACE_ASSERT (statusbar_p);
    Common_UI_GTK_StatusContextIdsIterator_t iterator_10 =
      data_p->UIState->contextIds.find (COMMON_UI_GTK_STATUSCONTEXT_INFORMATION);
    ACE_ASSERT (iterator_10 != data_p->UIState->contextIds.end ());
    std::string status_string = ACE_TEXT_ALWAYS_CHAR ("loading \"");
    status_string += data_p->title;
    status_string += ACE_TEXT_ALWAYS_CHAR ("\"");
    gtk_statusbar_push (statusbar_p,
                        (*iterator_10).second,
                        status_string.c_str ());

    // step2: update configuration
    GtkSpinButton* spin_button_p = NULL;
    ACE_INET_Addr host_address, host_address_2;
    std::string URI_string, URI_string_2, directory_string, hostname_string, hostname_string_2, hostname_string_temp;
    bool use_SSL = false, use_SSL_2 = false;
    size_t position = std::string::npos;
    int result = -1;
    GtkTreeIter tree_iterator;
#if GTK_CHECK_VERSION (2,30,0)
    struct _GValue value = G_VALUE_INIT;
#else
    struct _GValue value;
    ACE_OS::memset (&value, 0, sizeof (struct _GValue));
#endif // GTK_CHECK_VERSION (2,30,0)
    GtkCheckButton* check_button_p = NULL;
    GtkFileChooserButton* file_chooser_button_p = NULL;
    gchar* directory_p = NULL;
    Net_ConnectionConfigurationsIterator_t iterator_1 = // audio
      data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_1 != data_p->configuration->connectionConfigurations.end ());
    Net_ConnectionConfigurationsIterator_t iterator_1b = // video
      data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1b"));
    ACE_ASSERT (iterator_1b != data_p->configuration->connectionConfigurations.end ());
    Net_ConnectionConfigurationsIterator_t iterator_1c = // m3u
      data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1c"));
    ACE_ASSERT (iterator_1c != data_p->configuration->connectionConfigurations.end ());
    Net_ConnectionConfigurationsIterator_t iterator_1d = // a/v
      data_p->configuration->connectionConfigurations.find (ACE_TEXT_ALWAYS_CHAR ("1d"));
    ACE_ASSERT (iterator_1d != data_p->configuration->connectionConfigurations.end ());
    Net_ConnectionConfigurationsIterator_t connection_configuration_iterator;
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1_ = // audio connection-
      data_p->configuration->streamConfiguration.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_1_ != data_p->configuration->streamConfiguration.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1b_ = // video connection-
      data_p->configuration->streamConfiguration_1b.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_1b_ != data_p->configuration->streamConfiguration_1b.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1c_ = // m3u connection-
      data_p->configuration->streamConfiguration_1c.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_1c_ != data_p->configuration->streamConfiguration_1c.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_1d_ = // a/v connection-
      data_p->configuration->streamConfiguration_1d.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_1d_ != data_p->configuration->streamConfiguration_1d.end ());

    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_2_ = // A/V output processing-
      data_p->configuration->streamConfiguration_2.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_2_ != data_p->configuration->streamConfiguration_2.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_3_ = // audio processing-
      data_p->configuration->streamConfiguration_3.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_3_ != data_p->configuration->streamConfiguration_3.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_4_ = // video processing-
      data_p->configuration->streamConfiguration_4.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_4_ != data_p->configuration->streamConfiguration_4.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_5_ = // a/v processing-
      data_p->configuration->streamConfiguration_5.find (ACE_TEXT_ALWAYS_CHAR (""));
    ACE_ASSERT (iterator_5_ != data_p->configuration->streamConfiguration_5.end ());
    Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_5b_ = // a/v processing-
      data_p->configuration->streamConfiguration_5.find (ACE_TEXT_ALWAYS_CHAR (STREAM_DEC_DECODER_LIBAV_DECODER_DEFAULT_NAME_STRING));
    ACE_ASSERT (iterator_5b_ != data_p->configuration->streamConfiguration_5.end ());

    Common_Image_Resolution_t resolution_s;

    Test_I_TCPConnector_t connector;
#if defined (SSL_SUPPORT)
    Test_I_SSLConnector_t ssl_connector;
#endif // SSL_SUPPORT
    Test_I_AsynchTCPConnector_t asynch_connector;

    Test_I_TCPConnector_1c_t connector_1c;
#if defined (SSL_SUPPORT)
    Test_I_SSLConnector_1c_t ssl_connector_1c;
#endif // SSL_SUPPORT
    Test_I_AsynchTCPConnector_1c_t asynch_connector_1c;

    //HTTP_Form_t HTTP_form;
    HTTP_Headers_t HTTP_headers;
    std::string protocol_string, protocol_string_2;
    struct Net_UserData user_data_s;

    // retrieve buffer size
    spin_button_p =
      GTK_SPIN_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINBUTTON_BUFFERSIZE_NAME)));
    ACE_ASSERT (spin_button_p);
    //static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_2).second)->socketConfiguration.bufferSize =
    //  static_cast<int> (gtk_spin_button_get_value_as_int (spin_button_p));

    // retrieve stream URLs and format
#if defined (RAPIDJSON_SUPPORT)
    const rapidjson::Value* formats_value_p =
      (data_p->formats.HasMember (ACE_TEXT_ALWAYS_CHAR ("requested_formats"))) ? &data_p->formats[ACE_TEXT_ALWAYS_CHAR ("requested_formats")]
                                                                               : NULL;
    data_p->isCombinedAVStream = (formats_value_p == NULL);
#endif // RAPIDJSON_SUPPORT

    GtkComboBox* combo_box_p =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_FORMAT_AUDIO_NAME)));
    ACE_ASSERT (combo_box_p);
    if (!gtk_combo_box_get_active_iter (combo_box_p,
                                        &tree_iterator))
    {
      ACE_DEBUG ((LM_ERROR,
                 ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
      return;
    } // end IF
    GtkListStore* list_store_p =
      GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_FORMAT_AUDIO_NAME)));
    ACE_ASSERT (list_store_p);
    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                              &tree_iterator,
                              1,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    guint format_index_i = g_value_get_uint (&value);
    g_value_unset (&value);
    std::string URL_string;
#if defined (RAPIDJSON_SUPPORT)
    const rapidjson::Value& format_value_r =
      formats_value_p ? formats_value_p->operator[] (format_index_i) :
                        data_p->formats;
    ACE_ASSERT (format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("url")));
    const rapidjson::Value& url_value_r = format_value_r[ACE_TEXT_ALWAYS_CHAR ("url")];
    ACE_ASSERT (url_value_r.IsString ());
    URL_string = url_value_r.GetString ();
#endif // RAPIDJSON_SUPPORT
    if (data_p->isCombinedAVStream)
      (*iterator_1d_).second.second->URL = URL_string;
    else
      (*iterator_1_).second.second->URL = URL_string;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                              &tree_iterator,
                              2,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.channels =
      g_value_get_uint (&value);
    g_value_unset (&value);
    data_p->configuration->streamConfiguration_5.configuration_->mediaType.audio.channels =
      data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.channels;
    data_p->configuration->streamConfiguration_2.configuration_->mediaType.audio.channels =
      data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.channels;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                              &tree_iterator,
                              3,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.sampleRate =
      g_value_get_uint (&value);
    g_value_unset (&value);
    data_p->configuration->streamConfiguration_5.configuration_->mediaType.audio.sampleRate =
      data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.sampleRate;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                              &tree_iterator,
                              4,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.codecId =
      static_cast<enum AVCodecID> (g_value_get_uint (&value));
    g_value_unset (&value);
    (*iterator_3_).second.second->codecConfiguration->codecId =
      data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.codecId;
    data_p->configuration->streamConfiguration_5.configuration_->mediaType.audio.codecId =
      data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.codecId;
    (*iterator_5b_).second.second->codecConfiguration->codecId =
      data_p->configuration->streamConfiguration_3.configuration_->mediaType.audio.codecId;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                              &tree_iterator,
                              5,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
    (*iterator_3_).second.second->inputFormat = g_value_get_string (&value);
    g_value_unset (&value);
    (*iterator_5_).second.second->inputFormat =
      (*iterator_3_).second.second->inputFormat;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_p),
                              &tree_iterator,
                              6,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
    protocol_string = g_value_get_string (&value);
    g_value_unset (&value);

    GtkComboBox* combo_box_2 =
      GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                             ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_FORMAT_VIDEO_NAME)));
    ACE_ASSERT (combo_box_2);
    if (!gtk_combo_box_get_active_iter (combo_box_2,
                                        &tree_iterator))
    {
      ACE_DEBUG ((LM_ERROR,
                 ACE_TEXT ("failed to gtk_combo_box_get_active_iter(), returning\n")));
      return;
    } // end IF
    GtkListStore* list_store_2 =
      GTK_LIST_STORE (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_LISTSTORE_FORMAT_VIDEO_NAME)));
    ACE_ASSERT (list_store_2);
    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              1,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    format_index_i = g_value_get_uint (&value);
    g_value_unset (&value);
    std::string URL_string_2;
#if defined (RAPIDJSON_SUPPORT)
    const rapidjson::Value& format_value_2 =
      formats_value_p ? formats_value_p->operator[] (format_index_i) :
                        data_p->formats;
    ACE_ASSERT (format_value_2.HasMember (ACE_TEXT_ALWAYS_CHAR ("url")));
    const rapidjson::Value& url_value_2 = format_value_2[ACE_TEXT_ALWAYS_CHAR ("url")];
    ACE_ASSERT (url_value_2.IsString ());
    URL_string_2 = url_value_2.GetString ();
#endif // RAPIDJSON_SUPPORT
    if (data_p->isCombinedAVStream)
      (*iterator_1d_).second.second->URL = URL_string_2;
    else
    {
      (*iterator_1b_).second.second->URL = URL_string_2;
      (*iterator_1c_).second.second->URL = URL_string_2;
    } // end ELSE

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              2,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    resolution_s.cx = g_value_get_uint (&value);
#else
    resolution_s.width = g_value_get_uint (&value);
#endif // ACE_WIN32 || ACE_WIN64
    g_value_unset (&value);
    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              3,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    resolution_s.cy = g_value_get_uint (&value);
#else
    resolution_s.height = g_value_get_uint (&value);
#endif // ACE_WIN32 || ACE_WIN64
    g_value_unset (&value);
    data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.resolution =
      resolution_s;
    data_p->configuration->streamConfiguration_5.configuration_->mediaType.video.resolution =
      resolution_s;
    data_p->configuration->streamConfiguration_2.configuration_->mediaType.video.resolution =
      resolution_s;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              4,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.frameRate =
      { static_cast<int> (g_value_get_uint (&value)), 1 };
    g_value_unset (&value);
    data_p->configuration->streamConfiguration_5.configuration_->mediaType.video.frameRate =
      data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.frameRate;
    data_p->configuration->streamConfiguration_2.configuration_->mediaType.video.frameRate =
      data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.frameRate;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              5,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_UINT);
    data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.codecId =
      static_cast<enum AVCodecID> (g_value_get_uint (&value));
    g_value_unset (&value);
    (*iterator_4_).second.second->codecConfiguration->codecId =
      data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.codecId;
    (*iterator_5b_).second.second->codecConfiguration->codecId =
      data_p->configuration->streamConfiguration_4.configuration_->mediaType.video.codecId;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              6,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
    (*iterator_4_).second.second->inputFormat = g_value_get_string (&value);
    g_value_unset (&value);
    (*iterator_5b_).second.second->inputFormat =
      (*iterator_4_).second.second->inputFormat;

    gtk_tree_model_get_value (GTK_TREE_MODEL (list_store_2),
                              &tree_iterator,
                              7,
                              &value);
    ACE_ASSERT (G_VALUE_TYPE (&value) == G_TYPE_STRING);
    protocol_string_2 = g_value_get_string (&value);
    g_value_unset (&value);

    if (!HTTP_Tools::parseURL (URL_string,
                               host_address,
                               hostname_string,
                               URI_string,
                               use_SSL))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to HTTP_Tools::parseURL(\"%s\"), returning\n"),
                  ACE_TEXT (URL_string.c_str ())));
      return;
    } // end IF
    if (!HTTP_Tools::parseURL (URL_string_2,
                               host_address_2,
                               hostname_string_2,
                               URI_string_2,
                               use_SSL_2))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to HTTP_Tools::parseURL(\"%s\"), returning\n"),
                  ACE_TEXT (URL_string_2.c_str ())));
      return;
    } // end IF

    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.hostname =
      hostname_string;
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.hostname =
      hostname_string_2;
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.hostname =
      hostname_string_2;
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.hostname =
      hostname_string;

    hostname_string_temp = hostname_string;
    position =
      hostname_string_temp.find_last_of (':', std::string::npos);
    if (position == std::string::npos)
    {
      hostname_string_temp += ':';
      std::ostringstream converter;
      converter << (use_SSL ? HTTPS_DEFAULT_SERVER_PORT
                            : HTTP_DEFAULT_SERVER_PORT);
      hostname_string_temp += converter.str ();
    } // end IF

    result =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                            AF_INET);
    if (result == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", returning\n"),
                  ACE_TEXT (hostname_string_temp.c_str ())));
      return;
    } // end IF
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.useLoopBackDevice =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.address.is_loopback ();

    hostname_string_temp = hostname_string_2;
    position =
      hostname_string_temp.find_last_of (':', std::string::npos);
    if (position == std::string::npos)
    {
      hostname_string_temp += ':';
      std::ostringstream converter;
      converter << (use_SSL_2 ? HTTPS_DEFAULT_SERVER_PORT
                              : HTTP_DEFAULT_SERVER_PORT);
      hostname_string_temp += converter.str ();
    } // end IF

    result =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                             AF_INET);
    if (result == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", returning\n"),
                  ACE_TEXT (hostname_string_temp.c_str ())));
      return;
    } // end IF
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.useLoopBackDevice =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address.is_loopback ();

    result =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                             AF_INET);
    if (result == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", returning\n"),
                  ACE_TEXT (hostname_string_temp.c_str ())));
      return;
    } // end IF
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.useLoopBackDevice =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.address.is_loopback ();

    result =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.address.set (hostname_string_temp.c_str (),
                                                                                                                             AF_INET);
    if (result == -1)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to ACE_INET_Addr::set(\"%s\"): \"%m\", returning\n"),
                  ACE_TEXT (hostname_string_temp.c_str ())));
      return;
    } // end IF
    static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.useLoopBackDevice =
      static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.address.is_loopback ();

    // save to file ?
    check_button_p =
      GTK_CHECK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_SAVE_NAME)));
    ACE_ASSERT (check_button_p);
    if (!gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (check_button_p)))
    {
      (*iterator_2_).second.second->targetFileName.clear (); // A/V output
      (*iterator_3_).second.second->targetFileName.clear (); // audio-
      (*iterator_4_).second.second->targetFileName.clear (); // video-
      (*iterator_5_).second.second->targetFileName.clear (); // a/v-
      goto continue_;
    } // end IF
    // retrieve output filename
    file_chooser_button_p =
      GTK_FILE_CHOOSER_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_FILECHOOSERBUTTON_SAVE_NAME)));
    ACE_ASSERT (file_chooser_button_p);
    directory_p =
      gtk_file_chooser_get_current_folder (GTK_FILE_CHOOSER (file_chooser_button_p));
    if (!directory_p)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to gtk_file_chooser_get_current_folder(), returning\n")));
      return;
    } // end IF
    directory_string = directory_p;
    g_free (directory_p); directory_p = NULL;
    ACE_ASSERT (Common_File_Tools::isDirectory (directory_string));
    (*iterator_2_).second.second->targetFileName = directory_string;
    (*iterator_2_).second.second->targetFileName += ACE_DIRECTORY_SEPARATOR_STR_A;
    (*iterator_2_).second.second->targetFileName +=
      ACE_TEXT_ALWAYS_CHAR (TEST_I_URLSTREAMLOAD_DEFAULT_OUTPUT_FILE);
    (*iterator_3_).second.second->targetFileName =
      (*iterator_2_).second.second->targetFileName;
    (*iterator_4_).second.second->targetFileName =
      (*iterator_2_).second.second->targetFileName;
    (*iterator_5_).second.second->targetFileName =
      (*iterator_2_).second.second->targetFileName;

continue_:
    //HTTP_headers.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Host"), hostname_string));
#if defined (RAPIDJSON_SUPPORT)
    ACE_ASSERT (format_value_r.HasMember (ACE_TEXT_ALWAYS_CHAR ("http_headers")));
    const rapidjson::Value& headers_value_r = format_value_r[ACE_TEXT_ALWAYS_CHAR ("http_headers")];
    ACE_ASSERT (headers_value_r.IsObject ());
    for (rapidjson::Value::ConstMemberIterator iterator_7 = headers_value_r.MemberBegin ();
         iterator_7 != headers_value_r.MemberEnd ();
         ++iterator_7)
    { ACE_ASSERT (iterator_7->name.IsString ());
      ACE_ASSERT (iterator_7->value.IsString ());
      HTTP_headers.insert (std::make_pair (iterator_7->name.GetString (),
                                           iterator_7->value.GetString ()));
    } // end FOR
#endif // RAPIDJSON_SUPPORT
    (*iterator_1_).second.second->HTTPHeaders = HTTP_headers;

    HTTP_headers.clear ();
    //HTTP_headers.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Host"), hostname_string_2));
#if defined (RAPIDJSON_SUPPORT)
    ACE_ASSERT (format_value_2.HasMember (ACE_TEXT_ALWAYS_CHAR ("http_headers")));
    const rapidjson::Value& headers_value_2 = format_value_2[ACE_TEXT_ALWAYS_CHAR ("http_headers")];
    ACE_ASSERT (headers_value_2.IsObject ());
    for (rapidjson::Value::ConstMemberIterator iterator_7 = headers_value_2.MemberBegin ();
         iterator_7 != headers_value_2.MemberEnd ();
         ++iterator_7)
    { ACE_ASSERT (iterator_7->name.IsString ());
      ACE_ASSERT (iterator_7->value.IsString ());
      HTTP_headers.insert (std::make_pair (iterator_7->name.GetString (),
                                           iterator_7->value.GetString ()));
    } // end FOR
#endif // RAPIDJSON_SUPPORT
    if (protocol_string_2.empty ())
      (*iterator_1b_).second.second->HTTPHeaders = HTTP_headers;
    else
    {
      (*iterator_1c_).second.second->HTTPHeaders = HTTP_headers;
      (*iterator_1d_).second.second->HTTPHeaders = HTTP_headers;
      //(*iterator_1b_).second.second->HTTPHeaders = HTTP_headers;
      (*iterator_1b_).second.second->HTTPHeaders.clear ();
      HTTP_HeadersIterator_t headers_iterator =
        HTTP_headers.find (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_AGENT_STRING));
      if (headers_iterator != HTTP_headers.end ())
        (*iterator_1b_).second.second->HTTPHeaders.insert (*headers_iterator);
      //(*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_AGENT_STRING),
      //                                                                   ACE_TEXT_ALWAYS_CHAR ("curl/8.21.0")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_ACCEPT_STRING),
                                                                         ACE_TEXT_ALWAYS_CHAR ("*/*")));
      //(*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_CONNECTION_STRING),
      //                                                                   ACE_TEXT_ALWAYS_CHAR ("close")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_ACCEPT_ENCODING_STRING),
                                                                         ACE_TEXT_ALWAYS_CHAR ("identity;q=1, *;q=0")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_ACCEPT_LANGUAGE_STRING),
                                                                         ACE_TEXT_ALWAYS_CHAR ("en-US,en;q=0.9,de;q=0.8")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_PRIORITY_STRING),
                                                                         ACE_TEXT_ALWAYS_CHAR ("u=0, i")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Sec-Fetch-Dest"),
                                                                         ACE_TEXT_ALWAYS_CHAR ("document")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Sec-Fetch-Mode"),
                                                                         ACE_TEXT_ALWAYS_CHAR ("navigate")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Sec-Fetch-Site"),
                                                                         ACE_TEXT_ALWAYS_CHAR ("none")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Sec-Fetch-User"),
                                                                         ACE_TEXT_ALWAYS_CHAR ("?1")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR ("Upgrade-Insecure-Requests"),
                                                                         ACE_TEXT_ALWAYS_CHAR ("1")));
      (*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_RANGE_STRING),
                                                                         ACE_TEXT_ALWAYS_CHAR ("bytes=0-")));
      //std::string origin_header_value =
      //  (use_SSL_2 ? ACE_TEXT_ALWAYS_CHAR ("https") :
      //               ACE_TEXT_ALWAYS_CHAR ("http"));
      //origin_header_value += ACE_TEXT_ALWAYS_CHAR ("://");
      //origin_header_value += hostname_string_2;
      //(*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_ORIGIN_STRING),
      //                                                                   origin_header_value));
      //std::string referer_header_value = origin_header_value;
      //referer_header_value += ACE_TEXT_ALWAYS_CHAR ("/");
      //(*iterator_1b_).second.second->HTTPHeaders.insert (std::make_pair (ACE_TEXT_ALWAYS_CHAR (HTTP_PRT_HEADER_REFERER_STRING),
      //                                                                   referer_header_value));
    } // end ELSE

    if (data_p->isCombinedAVStream)
    {
      if (!data_p->AVStream->initialize (data_p->configuration->streamConfiguration_5))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize a/v stream, returning\n")));
        return;
      } // end IF
      data_p->AVStream->start ();
    } // end IF
    else
    {
      if (!data_p->AudioStream->initialize (data_p->configuration->streamConfiguration_3))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize audio stream, returning\n")));
        return;
      } // end IF
      data_p->AudioStream->start ();

      if (!data_p->VideoStream->initialize (data_p->configuration->streamConfiguration_4))
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to initialize video stream, returning\n")));
        return;
      } // end IF
      data_p->VideoStream->start ();
    } // end ELSE

    if (!data_p->AVOutputStream->initialize (data_p->configuration->streamConfiguration_2))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to initialize A/V output stream, returning\n")));
      return;
    } // end IF

    data_p->AVOutputStream->start ();
    const Stream_Module_t* module_p =
      data_p->AVOutputStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING));
    ACE_ASSERT (module_p);
    data_p->dispatch =
      dynamic_cast<Common_IDispatch*> (const_cast<Stream_Module_t*> (module_p)->writer ());
    ACE_ASSERT (data_p->dispatch);

    if (!data_p->videoUpdateEventSourceId) // *TODO*: why is this called several times ?
    {
      { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, data_p->UIState->lock);
        data_p->videoUpdateEventSourceId =
          g_timeout_add (COMMON_UI_REFRESH_DEFAULT_VIDEO_MS, // ms
                         idle_update_video_display_cb,
                         userData_in);
        ACE_ASSERT (data_p->videoUpdateEventSourceId > 0);
        data_p->UIState->eventSourceIds.insert (data_p->videoUpdateEventSourceId);
      } // end lock scope
    } // end IF

    // step3: connect to peers
    if (data_p->isCombinedAVStream)
    {
      if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
      {
#if defined (SSL_SUPPORT)
        if (use_SSL)
          data_p->AVHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                               *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second),
                                                               user_data_s,
                                                               static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.address,
                                                               true,
                                                               true,
                                                               0);
        else
#endif // SSL_SUPPORT
          data_p->AVHandle = Net_Client_Common_Tools::connect (connector,
                                                               *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second),
                                                               user_data_s,
                                                               static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.address,
                                                               true,
                                                               true,
                                                               0);
      } // end IF
      else
      {
#if defined (SSL_SUPPORT)
        // *TODO*: add SSL support to the proactor framework
        ACE_ASSERT (!use_SSL);
#endif // SSL_SUPPORT
        data_p->AVHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                             *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second),
                                                             user_data_s,
                                                             static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.address,
                                                             true,
                                                             true,
                                                             0);
      } // end ELSE
      if (data_p->AVHandle == ACE_INVALID_HANDLE)
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to connect to %s, returning\n"),
                    ACE_TEXT (Net_Common_Tools::IPAddressToString (static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1d).second)->socketConfiguration.address).c_str ())));
        return;
      } // end IF

      goto continue_2;
    } // end IF

    if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
    {
#if defined (SSL_SUPPORT)
      if (use_SSL)
        data_p->audioHandle = Net_Client_Common_Tools::connect (ssl_connector,
                                                                *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second),
                                                                user_data_s,
                                                                static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.address,
                                                                true,
                                                                true,
                                                                0);
      else
#endif // SSL_SUPPORT
        data_p->audioHandle = Net_Client_Common_Tools::connect (connector,
                                                                *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second),
                                                                user_data_s,
                                                                static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.address,
                                                                true,
                                                                true,
                                                                0);
    } // end IF
    else
    {
#if defined (SSL_SUPPORT)
      // *TODO*: add SSL support to the proactor framework
      ACE_ASSERT (!use_SSL);
#endif // SSL_SUPPORT
      data_p->audioHandle = Net_Client_Common_Tools::connect (asynch_connector,
                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second),
                                                              user_data_s,
                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.address,
                                                              true,
                                                              true,
                                                              0);
    } // end ELSE
    if (data_p->audioHandle == ACE_INVALID_HANDLE)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to connect to %s, returning\n"),
                  ACE_TEXT (Net_Common_Tools::IPAddressToString (static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1).second)->socketConfiguration.address).c_str ())));
      return;
    } // end IF

    connection_configuration_iterator =
      protocol_string_2.empty () ? iterator_1b : iterator_1c;
    if (data_p->configuration->dispatchConfiguration.dispatch == COMMON_EVENT_DISPATCH_REACTOR)
    {
#if defined (SSL_SUPPORT)
      if (use_SSL_2)
        data_p->videoHandle = protocol_string_2.empty () ? Net_Client_Common_Tools::connect (ssl_connector,
                                                                                             *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                                                             user_data_s,
                                                                                             static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                                                             true,
                                                                                             true,
                                                                                             0)
                                                          : Net_Client_Common_Tools::connect (ssl_connector_1c,
                                                                                              *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second),
                                                                                              user_data_s,
                                                                                              static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.address,
                                                                                              true,
                                                                                              true,
                                                                                              0);
      else
#endif // SSL_SUPPORT
        data_p->videoHandle = protocol_string_2.empty () ? Net_Client_Common_Tools::connect (connector,
                                                                                             *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                                                             user_data_s,
                                                                                             static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                                                             true,
                                                                                             true,
                                                                                             0)
                                                         : Net_Client_Common_Tools::connect (connector_1c,
                                                                                             *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second),
                                                                                             user_data_s,
                                                                                             static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.address,
                                                                                             true,
                                                                                             true,
                                                                                             0);
    } // end IF
    else
    {
#if defined (SSL_SUPPORT)
      // *TODO*: add SSL support to the proactor framework
      ACE_ASSERT (!use_SSL_2);
#endif // SSL_SUPPORT
      data_p->videoHandle = protocol_string_2.empty () ? Net_Client_Common_Tools::connect (asynch_connector,
                                                                                           *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second),
                                                                                           user_data_s,
                                                                                           static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1b).second)->socketConfiguration.address,
                                                                                           true,
                                                                                           true,
                                                                                           0)
                                                       : Net_Client_Common_Tools::connect (asynch_connector_1c,
                                                                                           *static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second),
                                                                                           user_data_s,
                                                                                           static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*iterator_1c).second)->socketConfiguration.address,
                                                                                           true,
                                                                                           true,
                                                                                           0);
    } // end ELSE
    if (data_p->videoHandle == ACE_INVALID_HANDLE)
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to connect to %s, returning\n"),
                  ACE_TEXT (Net_Common_Tools::IPAddressToString (static_cast<Test_I_URLStreamLoad_ConnectionConfiguration_t*> ((*connection_configuration_iterator).second)->socketConfiguration.address).c_str ())));
      return;
    } // end IF

continue_2:
    success = true;
    if (!success)
      goto error;

    // step3: start progress reporting
    //spinner_p =
    //  GTK_SPINNER (gtk_builder_get_object ((*iterator).second.second,
    //                                       ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_SPINNER_NAME)));
    //ACE_ASSERT (spinner_p);
    //gtk_widget_set_sensitive (GTK_WIDGET (spinner_p), TRUE);
    //gtk_spinner_start (spinner_p);
    progress_bar_p =
      GTK_PROGRESS_BAR (gtk_builder_get_object ((*iterator).second.second,
                                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_PROGRESSBAR_NAME)));
    ACE_ASSERT (progress_bar_p);
    gtk_widget_set_sensitive (GTK_WIDGET (progress_bar_p),
                              TRUE);
#if GTK_CHECK_VERSION (3,0,0)
    gtk_progress_bar_set_show_text (progress_bar_p, TRUE);
#else
    gtk_progress_set_show_text (GTK_PROGRESS (progress_bar_p), TRUE);
#endif // GTK_CHECK_VERSION (3,0,0) 
    gtk_progress_bar_set_text (progress_bar_p,
                               ACE_TEXT_ALWAYS_CHAR (""));

    if (!data_p->progressData.eventSourceId)
    { ACE_GUARD (ACE_SYNCH_MUTEX, aGuard, data_p->UIState->lock);
      data_p->progressData.eventSourceId =
        //g_idle_add_full (G_PRIORITY_DEFAULT_IDLE, // _LOW doesn't work (on Win32)
        //                 idle_update_progress_cb,
        //                 &data_p->progressData,
        //                 NULL);
        g_timeout_add (//G_PRIORITY_DEFAULT_IDLE,            // _LOW doesn't work (on Win32)
                       COMMON_UI_REFRESH_DEFAULT_PROGRESS_MS, // ms (?)
                       idle_update_progress_cb,
                       &data_p->progressData);//,
//                       NULL);
      if (data_p->progressData.eventSourceId > 0)
        data_p->UIState->eventSourceIds.insert (data_p->progressData.eventSourceId);
      else
      {
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to g_timeout_add_full(idle_update_progress_cb): \"%m\", aborting\n")));
        goto error;
      } // end IF
    } // end IF

    return;
  } // end IF

  // --> disconnect

  // step1: update widgets
  gtk_button_set_label (GTK_BUTTON (toggleButton_in),
                        GTK_STOCK_CONNECT);
  //gtk_widget_set_sensitive (GTK_WIDGET (box_p),
  //                          TRUE);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
                            TRUE);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_2),
                            TRUE);

  iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->audioHandle));
#else
    iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->audioHandle));
#endif // ACE_WIN32 || ACE_WIN64
  if (iconnection_p)
  {
    iconnection_p->abort ();
    iconnection_p->decrease (); iconnection_p = NULL;
  } // end IF
  data_p->audioHandle = ACE_INVALID_HANDLE;

  iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->videoHandle));
#else
    iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->videoHandle));
#endif // ACE_WIN32 || ACE_WIN64
  if (iconnection_p)
  {
    iconnection_p->abort ();
    iconnection_p->decrease (); iconnection_p = NULL;
  } // end IF
  data_p->videoHandle = ACE_INVALID_HANDLE;

  iconnection_p =
#if defined (ACE_WIN32) || defined (ACE_WIN64)
    iconnection_manager_p->get (reinterpret_cast<Net_ConnectionId_t> (data_p->AVHandle));
#else
    iconnection_manager_p->get (static_cast<Net_ConnectionId_t> (data_p->AVHandle));
#endif // ACE_WIN32 || ACE_WIN64
  if (iconnection_p)
  {
    iconnection_p->abort ();
    iconnection_p->decrease (); iconnection_p = NULL;
  } // end IF
  data_p->AVHandle = ACE_INVALID_HANDLE;

  if (data_p->videoUpdateEventSourceId)
  {
    g_source_remove (data_p->videoUpdateEventSourceId);
    data_p->videoUpdateEventSourceId = 0;
  } // end IF

  data_p->AudioStream->stop (false,
                             false,
                             true);
  data_p->VideoStream->stop (false,
                             false,
                             true);
  data_p->AVStream->stop (false,
                          false,
                          true);

  data_p->AVOutputStream->stop (false,
                                false,
                                true);

  return;

error:
  gtk_button_set_label (GTK_BUTTON (toggleButton_in),
                        GTK_STOCK_CONNECT);
  //gtk_widget_set_sensitive (GTK_WIDGET (box_p),
  //                          TRUE);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_p),
                            TRUE);
  gtk_widget_set_sensitive (GTK_WIDGET (frame_2),
                            TRUE);

  un_toggling_connect = true;
  gtk_toggle_button_set_active (toggleButton_in,
                                FALSE);

  data_p->AudioStream->stop (false,
                             false,
                             true);
  data_p->VideoStream->stop (false,
                             false,
                             true);
  data_p->AVStream->stop (false,
                          false,
                          true);

  data_p->AVOutputStream->stop (false,
                                false,
                                true);
} // toggle_button_connect_toggled_cb

void
entry_url_activate_cb (GtkEntry* entry_in,
                       gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::entry_url_activate_cb"));

  ACE_UNUSED_ARG (entry_in);

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  GtkButton* button_p =
    GTK_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_BUTTON_LOAD_NAME)));
  ACE_ASSERT (button_p);

  gtk_button_clicked (button_p);
} // entry_url_activate_cb

void
scale_volume_value_changed_cb (GtkRange* range_in,
                               gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::scale_volume_value_changed_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);

  gdouble value_d = gtk_range_get_value (range_in);
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  if (!data_p->volumeControl)
    return;
  HRESULT result =
    data_p->volumeControl->SetMasterVolume (static_cast<float> (value_d / 100.0),
                                            NULL);
    //data_p->volumeControl->SetMasterVolumeLevelScalar (static_cast<float> (value_d / 100.0),
    //                                                   NULL);
  ACE_ASSERT (SUCCEEDED (result));
#else
  bool use_pipewire_b =
    data_p->configuration->streamConfiguration_2.configuration_->renderer == STREAM_DEVICE_RENDERER_PIPEWIRE;
  if (use_pipewire_b)
  {
#if defined (LIBPIPEWIRE_SUPPORT)
    ACE_ASSERT (data_p->pipewireConfiguration->loop);
    // pw_thread_loop_lock (data_p->pipewireConfiguration->loop);
    if (!Stream_MediaFramework_Pipewire_Tools::setVolumeLevel (//data_p->pipewireConfiguration->loop,
                                                               data_p->pipewireConfiguration->stream,
                                                               2,
                                                               value_d / data_p->maxVolumeLevel))
    {
      ACE_DEBUG ((LM_ERROR,
                  ACE_TEXT ("failed to Stream_MediaFramework_Pipewire_Tools::setVolumeLevel(), continuing\n")));
    } // end IF
    // pw_thread_loop_unlock (data_p->pipewireConfiguration->loop);
#endif // LIBPIPEWIRE_SUPPORT
  } // end IF
  else
  {
    if (!data_p->mixerHandle || !data_p->volumeControl)
      return;
    // snd_mixer_handle_events (data_p->mixerHandle);
    snd_mixer_selem_set_playback_volume_all (data_p->volumeControl,
                                             static_cast<long> (value_d));
  } // end ELSE
#endif // ACE_WIN32 || ACE_WIN64
} // scale_volume_value_changed_cb

void
combobox_format_changed_cb (GtkWidget* combobox_in,
                            gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::combobox_format_changed_cb"));

  ACE_UNUSED_ARG (combobox_in);

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  GtkComboBox* combo_box_p =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_FORMAT_AUDIO_NAME)));
  ACE_ASSERT (combo_box_p);
  GtkTreeIter iterator_2, iterator_3;
  if (!gtk_combo_box_get_active_iter (combo_box_p,
                                      &iterator_2))
    return;
  GtkComboBox* combo_box_2 =
    GTK_COMBO_BOX (gtk_builder_get_object ((*iterator).second.second,
                                           ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_COMBOBOX_FORMAT_VIDEO_NAME)));
  ACE_ASSERT (combo_box_2);
  if (!gtk_combo_box_get_active_iter (combo_box_2,
                                      &iterator_3))
    return;

  GtkToggleButton* toggle_button_p =
    GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                               ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_TOGGLEBUTTON_CONNECT_NAME)));
  gtk_widget_set_sensitive (GTK_WIDGET (toggle_button_p),
                            TRUE);
} // combobox_format_changed_cb

#if GTK_CHECK_VERSION (3,0,0)
gboolean
drawingarea_draw_cb (GtkWidget* widget_in,
                     cairo_t* context_in,
                     gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::drawingarea_draw_cb"));

  // sanity check(s)
  ACE_ASSERT (context_in);
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  if (!data_p->dispatch)
    return FALSE; // propagate further

  try {
    data_p->dispatch->dispatch (context_in);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_IDispatch::dispatch(), continuing\n")));
  }

  return TRUE; // do not propagate further
}
#else
gboolean
drawingarea_expose_event_cb (GtkWidget* widget_in,
                             GdkEvent* event_in,
                             gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::drawingarea_expose_event_cb"));

  ACE_UNUSED_ARG (event_in);

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  if (!data_p->dispatch)
    return FALSE; // propagate further

  // sanity check(s)
  cairo_t* context_p =
    gdk_cairo_create (GDK_DRAWABLE (gtk_widget_get_window (widget_in)));
  if (unlikely (!context_p))
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gdk_cairo_create(), aborting\n")));
    return FALSE; // propagate further
  } // end IF

  try {
    data_p->dispatch->dispatch (context_p);
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Common_IDispatch::dispatch(), continuing\n")));
  }

  cairo_destroy (context_p); context_p = NULL;

  return TRUE; // do not propagate further
} // drawingarea_expose_event_cb
#endif // GTK_CHECK_VERSION (3,0,0)

gboolean
drawing_area_resize_end (gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::drawing_area_resize_end"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
   GtkToggleButton* toggle_button_p =
     GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_FULLSCREEN_NAME)));
  ACE_ASSERT (toggle_button_p);
  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              (gtk_toggle_button_get_active (toggle_button_p) ? ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)
                                                                                              : ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_NAME))));
  ACE_ASSERT (drawing_area_p);

  GtkAllocation allocation_s;
  gtk_widget_get_allocation (GTK_WIDGET (drawing_area_p),
                             &allocation_s);

  //ACE_DEBUG ((LM_DEBUG,
  //           ACE_TEXT ("window resized to %dx%d\n"),
  //           allocation_s.width, allocation_s.height));

  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_2 =
    data_p->configuration->streamConfiguration_2.find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_LIBAV_RESIZE_DEFAULT_NAME_STRING));
  ACE_ASSERT (iterator_2 != data_p->configuration->streamConfiguration_2.end ());
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  (*iterator_2).second.second->outputFormat.video.resolution.cy =
    allocation_s.height;
  (*iterator_2).second.second->outputFormat.video.resolution.cx =
    allocation_s.width;
#else
  (*iterator_2).second.second->outputFormat.video.resolution.height =
    allocation_s.height;
  (*iterator_2).second.second->outputFormat.video.resolution.width =
    allocation_s.width;
#endif // ACE_WIN32 || ACE_WIN64

  ACE_ASSERT (data_p->AVOutputStream);
  if (!data_p->AVOutputStream->isRunning ())
    return G_SOURCE_REMOVE;

  // *NOTE*: two things need doing (see below):
  //         [- drop inbound frames until the 'resize' session message is through]
  //         - enqueue a 'resize' session message

  //// step1:
  //const Stream_Module_t* module_p =
  //  data_p->AVStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING));
  //ACE_ASSERT (module_p);
  //Stream_Visualization_IResize* iresize_p =
  //  dynamic_cast<Stream_Visualization_IResize*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  //ACE_ASSERT (iresize_p);
  //try {
  //  iresize_p->resizing ();
  //} catch (...) {
  //  ACE_DEBUG ((LM_ERROR,
  //             ACE_TEXT ("caught exception in Stream_Visualization_IResize::resizing(), aborting\n")));
  //  return G_SOURCE_REMOVE;
  //}

  // step2
  data_p->AVOutputStream->notify (STREAM_SESSION_MESSAGE_RESIZE,
                                  false, // recurse upstream ?
                                  true); // expedite ?

  return G_SOURCE_REMOVE;
} // drawing_area_resize_end

void
drawingarea_size_allocate_cb (GtkWidget* widget_in,
                              GdkRectangle* allocation_in,
                              gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::drawingarea_size_allocate_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->AVOutputStream);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)));
  ACE_ASSERT (drawing_area_p);

  bool delay_resize_b = true;
  Stream_Module_t* module_p = NULL;
  Stream_Visualization_IResize* iresize_p = NULL;

  if (widget_in == GTK_WIDGET (drawing_area_p))
  {
    if (allocation_in->width <= 1 || allocation_in->height <= 1) // minimized ?
      return;
    delay_resize_b = false;
  } // end IF

  if (!data_p->AVOutputStream->isRunning ())
    goto continue_;

         // *NOTE*: two things need doing:
         //         - drop inbound frames until the 'resize' session message is through
         //         - enqueue a 'resize' session message
         //         The second item is done in a timeout callback to avoid multiple
         //         messages during resizing

         // step1:
  module_p =
    const_cast<Stream_Module_t*> (data_p->AVOutputStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING)));
  ACE_ASSERT (module_p);
  iresize_p =
    dynamic_cast<Stream_Visualization_IResize*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  ACE_ASSERT (iresize_p);
  try {
    iresize_p->resizing ();
  } catch (...) {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("caught exception in Stream_Visualization_IResize::resizing(), aborting\n")));
    return;
  }

continue_:
  if (unlikely (!delay_resize_b))
  {
    drawing_area_resize_end (userData_in);
    return;
  } // end IF

  static gint timer_id = 0;
  if (timer_id == 0)
  {
    timer_id = g_timeout_add (300, drawing_area_resize_end, userData_in);
    return;
  } // end IF
  g_source_remove (timer_id);
  timer_id = g_timeout_add (300, drawing_area_resize_end, userData_in);
} // drawingarea_size_allocate_cb

gint
button_about_clicked_cb (GtkWidget* widget_in,
                         gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::button_about_clicked_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);

  Common_UI_GTK_Manager_t* gtk_manager_p =
    COMMON_UI_GTK_MANAGER_SINGLETON::instance ();
  ACE_ASSERT (gtk_manager_p);
  const Common_UI_GTK_State_t& state_r = gtk_manager_p->getR ();

  Common_UI_GTK_BuildersConstIterator_t iterator =
    state_r.builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  // sanity check(s)
  ACE_ASSERT (iterator != state_r.builders.end ());

  // retrieve about dialog handle
  GtkDialog* about_dialog =
    GTK_DIALOG (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_ABOUT_NAME)));
  if (!about_dialog)
  {
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to gtk_builder_get_object(\"%s\"): \"%m\", aborting\n"),
                ACE_TEXT (TEST_I_UI_GTK_DIALOG_ABOUT_NAME)));
    return TRUE; // propagate
  } // end IF

  // run dialog
  gint result = gtk_dialog_run (about_dialog);
  switch (result)
  {
    case GTK_RESPONSE_ACCEPT:
      break;
    default:
      break;
  } // end SWITCH
  gtk_widget_hide (GTK_WIDGET (about_dialog));

  return FALSE;
} // button_about_clicked_cb

gint
button_quit_clicked_cb (GtkWidget* widget_in,
                        gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::button_quit_clicked_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->AVStream);

  data_p->AVStream->stop (true,
                          false,
                          true);

  // step1: remove event sources
  { ACE_Guard<ACE_Thread_Mutex> aGuard (data_p->UIState->lock);
    for (Common_UI_GTK_EventSourceIdsIterator_t iterator = data_p->UIState->eventSourceIds.begin ();
         iterator != data_p->UIState->eventSourceIds.end ();
         iterator++)
      if (!g_source_remove (*iterator))
        ACE_DEBUG ((LM_ERROR,
                    ACE_TEXT ("failed to g_source_remove(%u), continuing\n"),
                    *iterator));
    data_p->UIState->eventSourceIds.clear ();
  } // end lock scope

  // step2: initiate shutdown sequence
  int result = -1;
#if defined (ACE_WIN32) || defined (ACE_WIN64)
  int signal = SIGINT;
#else
  int signal = SIGQUIT;
#endif
  result = ACE_OS::raise (signal);
  if (result == -1)
    ACE_DEBUG ((LM_ERROR,
                ACE_TEXT ("failed to ACE_OS::raise(%S): \"%m\", continuing\n"),
                signal));

  // step3: stop GTK event processing
  // *NOTE*: triggering UI shutdown here is more consistent, compared to doing
  //         it from the signal handler
  COMMON_UI_GTK_MANAGER_SINGLETON::instance ()->stop (false, // wait ?
                                                      true); // high priority ?

  return FALSE;
} // button_quit_clicked_cb

void
checkbutton_fullscreen_toggled_cb (GtkToggleButton* toggleButton_in,
                                   gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::checkbutton_fullscreen_toggled_cb"));

  // sanity check(s)
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    static_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->AVStream);
  ACE_ASSERT (data_p->configuration);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());
  Test_I_URLStreamLoad_StreamConfiguration_t::ITERATOR_T iterator_2 =
    data_p->configuration->streamConfiguration_2.find (ACE_TEXT_ALWAYS_CHAR (""));
  ACE_ASSERT (iterator_2 != data_p->configuration->streamConfiguration_2.end ());
  ACE_ASSERT ((*iterator_2).second.second->window.type == Common_UI_Window::TYPE_GTK);

  GtkDrawingArea* drawing_area_p =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_NAME)));
  ACE_ASSERT (drawing_area_p);
  GtkDrawingArea* drawing_area_2 =
    GTK_DRAWING_AREA (gtk_builder_get_object ((*iterator).second.second,
                                              ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DRAWINGAREA_FULLSCREEN_NAME)));
  ACE_ASSERT (drawing_area_2);

  GtkWindow* window_p =
    GTK_WINDOW (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_DIALOG_MAIN_NAME)));
  ACE_ASSERT (window_p);
  GtkWindow* window_2 =
    GTK_WINDOW (gtk_builder_get_object ((*iterator).second.second,
                                        ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_WINDOW_FULLSCREEN_NAME)));
  ACE_ASSERT (window_2);

  if (gtk_toggle_button_get_active (toggleButton_in))
  {
    guint num_signal_handlers =
      g_signal_handlers_block_by_func (G_OBJECT (drawing_area_2),
                                       (gpointer)drawingarea_size_allocate_cb,
                                       userData_in);
    ACE_ASSERT (num_signal_handlers == 1);
    gtk_widget_show (GTK_WIDGET (window_2));
    num_signal_handlers =
      g_signal_handlers_unblock_by_func (G_OBJECT (drawing_area_2),
                                         (gpointer)drawingarea_size_allocate_cb,
                                         userData_in);
    ACE_ASSERT (num_signal_handlers == 1);

    (*iterator_2).second.second->window.gdk_window =
      gtk_widget_get_window (GTK_WIDGET (drawing_area_2));

    gtk_window_maximize (window_2);
    // gtk_window_fullscreen (window_2);
    gtk_window_present (window_2); // bring to front

    gtk_window_iconify (window_p);
  } // end IF
  else
  {
    (*iterator_2).second.second->window.gdk_window =
      gtk_widget_get_window (GTK_WIDGET (drawing_area_p));

    gtk_window_deiconify (window_p);
    gtk_window_present (window_p); // bring to front

    g_signal_emit_by_name (G_OBJECT (drawing_area_p),
                           ACE_TEXT_ALWAYS_CHAR ("size-allocate"),
                           userData_in);

    //gtk_window_unfullscreen (window_2);
    gtk_window_unmaximize (window_2);

    gtk_widget_hide (GTK_WIDGET (window_2));
  } // end ELSE
  ACE_ASSERT ((*iterator_2).second.second->window.gdk_window);

  // if (!data_p->AVStream->isRunning ())
  //   return;

  // const Stream_Module_t* module_p = NULL;
  // module_p =
  //   data_p->AVStream->find (ACE_TEXT_ALWAYS_CHAR (STREAM_VIS_GTK_CAIRO_DEFAULT_NAME_STRING));
  // if (!module_p)
  // {
  //   ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s: failed to Stream_IStream::find(\"Display\"), returning\n"),
  //              ACE_TEXT (data_p->AVStream->name ().c_str ())));
  //   return;
  // } // end IF

  // Common_UI_IFullscreen* ifullscreen_p =
  //   dynamic_cast<Common_UI_IFullscreen*> (const_cast<Stream_Module_t*> (module_p)->writer ());
  // if (unlikely (!ifullscreen_p))
  // {
  //   ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("%s:%s: failed to dynamic_cast<Common_UI_IFullscreen*>(0x%@), returning\n"),
  //              ACE_TEXT (data_p->AVStream->name ().c_str ()),
  //              module_p->name (),
  //              const_cast<Stream_Module_t*> (module_p)->writer ()));
  //   return;
  // } // end IF
  // try {
  //   ifullscreen_p->toggle ();
  // } catch (...) {
  //   ACE_DEBUG ((LM_ERROR,
  //              ACE_TEXT ("caught exception in Common_UI_IFullscreen::toggle(), returning\n")));
  //   return;
  // }
} // checkbutton_fullscreen_toggled_cb

gboolean
key_cb (GtkWidget* widget_in,
        GdkEventKey* eventKey_in,
        gpointer userData_in)
{
  NETWORK_TRACE (ACE_TEXT ("::key_cb"));

  ACE_UNUSED_ARG (widget_in);

  // sanity check(s)
  ACE_ASSERT (eventKey_in);
  struct Test_I_URLStreamLoad_UI_CBData* data_p =
    reinterpret_cast<struct Test_I_URLStreamLoad_UI_CBData*> (userData_in);
  ACE_ASSERT (data_p);
  ACE_ASSERT (data_p->UIState);
  Common_UI_GTK_BuildersConstIterator_t iterator =
    data_p->UIState->builders.find (ACE_TEXT_ALWAYS_CHAR (COMMON_UI_DEFINITION_DESCRIPTOR_MAIN));
  ACE_ASSERT (iterator != data_p->UIState->builders.end ());

  switch (eventKey_in->keyval)
  {
#if GTK_CHECK_VERSION (3,0,0)
    case GDK_KEY_Escape:
    case GDK_KEY_f:
    case GDK_KEY_F:
#else
    case GDK_Escape:
    case GDK_f:
    case GDK_F:
#endif // GTK_CHECK_VERSION (3,0,0)
    {
      bool is_active_b = false;
      GtkToggleButton* toggle_button_p =
          GTK_TOGGLE_BUTTON (gtk_builder_get_object ((*iterator).second.second,
                                                   ACE_TEXT_ALWAYS_CHAR (TEST_I_UI_GTK_CHECKBUTTON_FULLSCREEN_NAME)));
      ACE_ASSERT (toggle_button_p);
      is_active_b = gtk_toggle_button_get_active (toggle_button_p);

     // sanity check(s)
#if GTK_CHECK_VERSION (3,0,0)
      if ((eventKey_in->keyval == GDK_KEY_Escape) &&
#else
      if ((eventKey_in->keyval == GDK_Escape) &&
#endif // GTK_CHECK_VERSION (3,0,0)
          !is_active_b)
        break; // <-- not in fullscreen mode, nothing to do

      gtk_toggle_button_set_active (toggle_button_p,
                                    !is_active_b);

      break;
    }
    default:
      return FALSE; // propagate
  } // end SWITCH

  return TRUE; // done (do not propagate further)
} // key_cb

gboolean
dialog_main_key_press_event_cb (GtkWidget* widget_in,
                                GdkEventKey* eventKey_in,
                                gpointer userData_in)
{
  return key_cb (widget_in,
                 eventKey_in,
                 userData_in);
} // dialog_main_key_press_event_cb

gboolean
window_fullscreen_key_press_event_cb (GtkWidget* widget_in,
                                      GdkEventKey* eventKey_in,
                                      gpointer userData_in)
{
  return key_cb (widget_in,
                 eventKey_in,
                 userData_in);
} // window_fullscreen_key_press_event_cb
#ifdef __cplusplus
}
#endif /* __cplusplus */
