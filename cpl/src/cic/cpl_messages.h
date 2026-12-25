/* Every text CarPlay shows on the CIC's screen, in one place to edit. Shared by
 * CPPlugin (src/plugin) and libcicplay (src/cic, src/net). The status line on
 * the CarPlay page joins up to five of them with " | ": libcicplay's status,
 * the display's message, then the voice, camera and sound notes.
 *
 * Only change the text between the quotes, and keep each %s (the code fills
 * it in). The display's messages are also written to plugin.log as they are.
 * Texts marked "compared" are matched by the code against the same define, so
 * editing them is safe.
 *
 * These English texts are also the keys of the translations in cpl_i18n.h: a
 * text edited here is shown in English until its row there is edited too. */
#ifndef CPL_MESSAGES_H
#define CPL_MESSAGES_H

/* ---- Page buttons (the same English as text= in CPPlugin.xml) ---- */
#define CPL_MSG_BTN_CONNECT "Connect"
#define CPL_MSG_BTN_OPEN "Open" /* instead of Connect while an iPhone is connected */
#define CPL_MSG_BTN_DISCONNECT "Disconnect"
#define CPL_MSG_BTN_SETTINGS "Settings"

/* ---- Connect ---- */
#define CPL_MSG_UNSUPPORTED_VERSION "Unsupported Version" /* no profile */
#define CPL_MSG_CONNECT_USB "Connect iPhone via USB"
#define CPL_MSG_CONNECT_AUTO "Starting CarPlay..."
#define CPL_MSG_ALREADY_RUNNING "Already running"
#define CPL_MSG_START_ERROR "CarPlay failed to start"
#define CPL_MSG_THREAD_ERROR "Thread error"
#define CPL_MSG_CLOSING_WAIT "Closing..."
#define CPL_MSG_CLOSING_LIVE "Closing..."
#define CPL_MSG_CLOSING_AUDIO "Closing..."
#define CPL_MSG_CLOSING "Closing..."
#define CPL_MSG_LIB_MISSING "Corrupt Install"
#define CPL_MSG_LIB_LOAD_FAILED "Corrupt Install"
#define CPL_MSG_LIB_INCOMPATIBLE "Unsupported Install"
#define CPL_MSG_DSP_LINK_FAILED "Video link failed"

/* ---- Status line while there is nothing else to say ---- */
#define CPL_MSG_IDLE "Waiting"

/* ---- Settings page (the Settings button): its rows and the note under them ---- */
#define CPL_MSG_S_LOGS "Logging"
#define CPL_MSG_S_AUTO "Auto-open"
#define CPL_MSG_S_NOT_SAVED "Not saved"
/* Why auto-open does not run, after its name: "Auto-open (crash)" */
#define CPL_MSG_AUTO_CRASH "crash" /* crashed during an auto start */
#define CPL_MSG_AUTO_NO_HMI "noHMI" /* HmiMain not supported */
#define CPL_MSG_AUTO_NO_USB "noUSB" /* no USB watch */
#define CPL_MSG_AUTO_PAUSE "pause" /* paused: starts failed */

/* settings.txt's rows and their pages (cpl_settings_hmi.h) */
#define CPL_MSG_S_DRIVE_ROW "Driver's side: "
#define CPL_MSG_S_DRIVE "Driver's side"
#define CPL_MSG_S_LEFT "Left"
#define CPL_MSG_S_RIGHT "Right"
#define CPL_MSG_S_PIC_ROW "Picture: " /* + the mode's name; the page's buttons say what it gives, too (cpl_picture.h) */
#define CPL_MSG_S_PIC "Picture"
#define CPL_MSG_S_SHARP "Sharp"
#define CPL_MSG_S_BALANCED "Balanced"
#define CPL_MSG_S_SMOOTH "Smooth"
#define CPL_MSG_S_SHARP_IS "Sharp: finest detail, least fluid"
#define CPL_MSG_S_BALANCED_IS "Balanced: softer, more fluid"
#define CPL_MSG_S_SMOOTH_IS "Smooth: softer, steadiest motion"
#define CPL_MSG_S_CHARGE_ROW "Charging by cable: "
#define CPL_MSG_S_CHARGE "Charging by cable"
#define CPL_MSG_S_OFF "Off"
#define CPL_MSG_S_DELAY_ROW "Disconnect delay: "
#define CPL_MSG_S_DELAY "Disconnect delay"
#define CPL_MSG_S_DELAY_NOTE "After the car is switched off"
#define CPL_MSG_S_GPS "Send car position to iPhone"
#define CPL_MSG_S_POPUPS "CIC messages over CarPlay"
#define CPL_MSG_S_AGAIN "Reconnect now"
/* a change that needs a new session (cpl_settings_hmi.h): the notes on its way */
#define CPL_MSG_S_WILL "A change restarts CarPlay"
#define CPL_MSG_S_SOON "CarPlay restarts in a moment"
#define CPL_MSG_S_CALL "CarPlay restarts after the call or Siri"
#define CPL_MSG_S_RESTARTS "CarPlay is restarting..."
#define CPL_MSG_S_BACK "CarPlay is connected again"
#define CPL_MSG_S_NEXT "Press Disconnect, then Connect" /* where this HmiMain cannot be asked to connect */
#define CPL_MSG_S_RESTART "Messages: after a restart of the CIC"
#define CPL_MSG_S_NOW "Now: "
#define CPL_MSG_S_VERSION "Version " /* + CPL_VERSION, where there is no note to show */

/* The About page (cpl_about_hmi.h). A word to the users, no condition of any licence. */
#define CPL_MSG_AB "About"
#define CPL_MSG_AB_NAME "CarPlay for BMW CIC"
#define CPL_MSG_AB_FREE "Free software, made by the community, for the community."
#define CPL_MSG_AB_PAID "If you paid for this, you have been ripped off."
#define CPL_MSG_AB_GET "Get it free at"
#define CPL_MSG_AB_URL "github.com/gozmanyoni/" /* a row each */
#define CPL_MSG_AB_URL2 "bmw-cic-androidauto-carplay"
#define CPL_MSG_AB_BASE "Built on:"
#define CPL_MSG_AB_PEOPLE "Credits:"
#define CPL_MSG_AB_TESTERS "Tested in their cars:"
#define CPL_MSG_AB_LOGS "and everyone else who tested and sent logs"
#define CPL_MSG_AB_PARTS "Third-party software:"
#define CPL_MSG_AB_LICENCE "Licences: parts GPLv3, parts PolyForm Noncommercial. Details: NOTICE"

/* Switching phones (cpl_switch_hmi.h): before the status, + the phone's name where it ends in a blank */
#define CPL_MSG_SWITCH_TO "Switching to "
#define CPL_MSG_RECONNECTING "Reconnecting..."
#define CPL_MSG_SWITCH_NOT_REACHED "Not reached: "
#define CPL_MSG_SWITCH_CABLE "Unplug the iPhone from USB first"
#define CPL_MSG_SWITCH_NO_DONGLE "No Wi-Fi adapter"

/* ---- "Phones" pages ---- */
#define CPL_MSG_PHONE_SWITCH "Switch to this phone"
#define CPL_MSG_PHONE_CONNECTING " (connecting...)"
#define CPL_MSG_PHONE_NONAME "iPhone " /* + the last four digits of its Bluetooth address */
#define CPL_MSG_PHONE_HERE " (connected)"
#define CPL_MSG_PHONE_IS_MAIN " (main)"
#define CPL_MSG_PHONE_IS_LAST " (last)"
#define CPL_MSG_PHONES_NONE "No phones yet"
#define CPL_MSG_PHONE_CONNECT "Connect"
#define CPL_MSG_PHONE_CONNECTED "Connected"
#define CPL_MSG_PHONE_CONNECT_BUSY "Connect: press Disconnect first"
#define CPL_MSG_PHONE_MAIN "Main phone"
#define CPL_MSG_PHONE_MAIN_NOT_SAVED "Main phone: could not be saved"
#define CPL_MSG_PHONE_REMOVE "Remove"
#define CPL_MSG_PHONE_REMOVE_BUSY "Remove: press Disconnect first"
#define CPL_MSG_PHONE_REMOVE_ASK "Remove " /* + the phone's name + CPL_MSG_PHONE_REMOVE_END */
#define CPL_MSG_PHONE_REMOVE_END "?"
#define CPL_MSG_PHONE_KEEP "Cancel"
/* ---- "Add a phone": the steps before the code. The texts with %s get the car's name as the iPhone lists it. ---- */
#define CPL_MSG_ADD_STEPS "On the iPhone, turn on Bluetooth and Wi-Fi and open Settings > Bluetooth. If \"%s\" is listed there already, tap it and choose Forget This Device. Then press Next."
#define CPL_MSG_ADD_WAIT "Now tap \"%s\" on the iPhone, under Settings > Bluetooth. The code shows here next."
#define CPL_MSG_ADD_AGAIN "Not paired. To try again, tap \"%s\" on the iPhone, under Settings > Bluetooth."
#define CPL_MSG_ADD_BUSY "A phone is connected. Press Disconnect on the CarPlay page, then Next."
#define CPL_MSG_ADD_NEXT "Next"
#define CPL_MSG_ADD_WAITING "Waiting for the iPhone..."
/* ---- Bluetooth pairing page: the code to compare with the one the iPhone shows. The text (an Info label) is
 * CPL_MSG_PAIR_WITH + name + ". " + CPL_MSG_PAIR_ASK; the code is a line of its own under it ---- */
#define CPL_MSG_PAIR_WITH "Pairing with " /* + the phone's name, or CPL_MSG_PAIR_NONAME */
#define CPL_MSG_PAIR_NONAME "an iPhone"
#define CPL_MSG_PAIR_CODE "Code: " /* + the 6 digits, "123 456" */
#define CPL_MSG_PAIR_ASK "Does the iPhone show the code below?"
#define CPL_MSG_PAIR_YES "Yes, pair"
#define CPL_MSG_PAIR_NO "No"
#define CPL_MSG_PAIR_ENDED "Not paired: try again from the iPhone" /* no answer in time, or the iPhone ended it */
/* ---- "Dark mode": its row in Settings ("Dark mode: " and the choice), its page's radio buttons and the line under them ---- */
#define CPL_MSG_DARK_ROW "Dark mode: "
#define CPL_MSG_DARK_NEVER "Never"
#define CPL_MSG_DARK_LIGHTS "With lights on"
#define CPL_MSG_DARK_NIGHT "At night"
#define CPL_MSG_DARK_ALWAYS "Always"
#define CPL_MSG_DARK_BEAM "Lights: "
#define CPL_MSG_DARK_ON "on"
#define CPL_MSG_DARK_OFF "off"
#define CPL_MSG_DARK_DAY "  Car: "
#define CPL_MSG_DARK_IS_DAY "day"
#define CPL_MSG_DARK_IS_NIGHT "night"
#define CPL_MSG_DARK_UNKNOWN "not known"

/* ---- Talking to the CIC ---- */
#define CPL_MSG_CIC_NOT_RESPONDING_RETRY "Not responding, try again"
#define CPL_MSG_CIC_NOT_RESPONDING "Not responding"
#define CPL_MSG_CIC_NO_COMMUNICATION "Cannot communicate"
#define CPL_MSG_CIC_THREAD "CIC thread error"
#define CPL_MSG_HMI_THREAD "HMI thread error"
#define CPL_MSG_WRONG_HMI_THREAD "Wrong HMI thread"
#define CPL_MSG_HMIMAIN_DIFFERENT "HmiMain not compatible"
#define CPL_MSG_AUDIO_SERVICE_MISSING "No audio service"
#define CPL_MSG_SERVICE_LAYOUT "Audio service mismatch"
#define CPL_MSG_LISTENER_FAILED "Listener failed"
#define CPL_MSG_ACTION_THREAD "Wrong thread (action)"
#define CPL_MSG_CALLBACK_THREAD "Wrong thread (callback)"
#define CPL_MSG_SOURCE_REFUSED "Video source refused"
#define CPL_MSG_SOURCE_NO_ANSWER "Video source timeout"
#define CPL_MSG_SOURCE_IN_USE "Video source in use, pick another source"
#define CPL_MSG_INPUT_FAILED "Video input failed"
#define CPL_MSG_INPUT_NOT_READY "Video input not ready, try again"
#define CPL_MSG_SOURCE_LATE "Video source late, try again"
#define CPL_MSG_SOURCE_NOT_POSSIBLE "HmiMain not compatible"
#define CPL_MSG_DISC_PLAYING "Disc playing, pick another source"
#define CPL_MSG_CIC_SLOW "CIC slow, try again"
#define CPL_MSG_OPERATION_FAILED "Operation failed"

/* ---- Video helper (cicaalive) and picture ---- */
#define CPL_MSG_LIVE_MISSING "Corrupt Install"
#define CPL_MSG_LIVE_START_FAILED "Video helper failed"
#define CPL_MSG_LIVE_ENDED "Video helper ended"
#define CPL_MSG_LIVE_OTHER "Video in use"
#define CPL_MSG_LAYER_BUSY "Video layer busy"
#define CPL_MSG_PIC_LIB_OLD "Unsupported Install"
#define CPL_MSG_PIC_NO_ROUTE "No picture: no DSP route"
#define CPL_MSG_PIC_NO_LAYERMGR "No picture: no layer manager"
#define CPL_MSG_PIC_SETUP_FAILED "No picture: setup failed"
#define CPL_MSG_PIC_LAYER_REFUSED "No picture: layer refused"
#define CPL_MSG_PIC_TIMEOUT "No picture: timeout"
#define CPL_MSG_PIC_LOST "Picture lost"
#define CPL_MSG_PIC_NONE "No picture"

/* ---- Display steps ---- */
#define CPL_MSG_PLAYER_STARTED "Playing"       /* compared; never shown */
#define CPL_MSG_PLAYER_STOPPED "Stopped"       /* compared */
#define CPL_MSG_PLAYER_ERROR "Stopped (error)" /* compared */
#define CPL_MSG_PLAYER_STOPPING "Stopping..."  /* compared */
#define CPL_MSG_PLAYER_PREPARING "Preparing..."
#define CPL_MSG_PLAYER_AUDIO "Connecting audio..."
#define CPL_MSG_PLAYER_PICTURE "Preparing picture..."
#define CPL_MSG_PLAYER_WAIT "Waiting for CIC..."
#define CPL_MSG_PLAYER_UNKNOWN "Unknown player"
#define CPL_MSG_PLAYER_STILL_CLOSING "Still closing, try again"
#define CPL_MSG_PLAYER_CLOSE_PENDING "Close pending"
#define CPL_MSG_PLAYER_CLOSE_UNCONFIRMED "Close not confirmed, try again"
#define CPL_MSG_PLAYER_CLOSE_REFUSED "Close refused, try again"
#define CPL_MSG_PLAYER_CONFIRM_TIMEOUT "CIC timeout"
#define CPL_MSG_PLAYER_HELPER_ERROR "Player error"
#define CPL_MSG_PLAYER_PREPARE_TIMEOUT "Video timeout"

/* ---- Notes added to the status line (each under 64 characters) ---- */
#define CPL_MSG_NOTE_NO_CAMERA_GUARD "No camera guard"
#define CPL_MSG_NOTE_MIC_REFUSED "Microphone refused"
#define CPL_MSG_NOTE_SOUND_LOST "Sound lost, reopen CarPlay"
#define CPL_MSG_NOTE_DECODER_NO_START "No sound: decoder did not start"
#define CPL_MSG_NOTE_DECODER_FAILED "No sound: decoder failed"

/* ---- iPhone session ---- */
#define CPL_MSG_STATE_WAITING "Waiting for iPhone"
#define CPL_MSG_STATE_CONNECTED "iPhone connected"
#define CPL_MSG_STATE_VERIFIED "iPhone verified"
#define CPL_MSG_STATE_SETTING_UP "Setting up..."
#define CPL_MSG_STATE_RUNNING "CarPlay running"
#define CPL_MSG_STATE_DISCONNECTED "iPhone disconnected"
#define CPL_MSG_USB_RESTARTING "Restarting USB..."
#define CPL_MSG_NO_IPHONE "No iPhone"
#define CPL_MSG_PAIRING_START "Pairing iPhone..."
#define CPL_MSG_PAIRING_UNLOCK "Unlock iPhone"
#define CPL_MSG_PAIRING_TRUST "Tap Trust on iPhone"
#define CPL_MSG_PAIRING_DENIED "User denied pairing"
#define CPL_MSG_MFI_MISSING "Invalid Certificate" /* MFi identity missing or not matching */
#define CPL_MSG_NO_DSP_ROUTE "No picture: no DSP route"
#define CPL_MSG_AIRPLAY_ERROR "Connection error"
#define CPL_MSG_IAP2_ERROR "Connection error"
#define CPL_MSG_IPHONE_NO_CONNECT "iPhone did not connect"
#define CPL_MSG_SESSION_ENDED "Session ended"
#define CPL_MSG_WL_STARTING "Starting wireless..."
#define CPL_MSG_WL_USB_ERROR "Wireless USB error"
#define CPL_MSG_WL_START_ERROR "Wireless error"
#define CPL_MSG_WL_WAITING "Waiting for iPhone..."
#define CPL_MSG_WL_BT_CONNECTED "Bluetooth connected"
#define CPL_MSG_WL_JOINED "iPhone joined Wi-Fi"
#define CPL_MSG_WL_HAS_ADDRESS "Looking for CarPlay..."
#define CPL_MSG_WL_NOT_STARTED "CarPlay did not start"
#define CPL_MSG_WL_ASKING "Starting CarPlay on iPhone..."

/* ---- Why a session ended (shown when it ends) ---- */
#define CPL_MSG_RESULT_IAP2_ENDED "iPhone disconnected"
#define CPL_MSG_RESULT_MFI_MISSING "Invalid Certificate"
#define CPL_MSG_RESULT_NO_DSP_ROUTE "No DSP route"
#define CPL_MSG_RESULT_AIRPLAY "CarPlay failed to start"
#define CPL_MSG_RESULT_WL_DONGLE "Wi-Fi dongle failed"
#define CPL_MSG_RESULT_WL_UNPLUGGED "Wi-Fi dongle unplugged"
#define CPL_MSG_RESULT_WL_BT "Bluetooth USB failed"
#define CPL_MSG_RESULT_WL_FAILED "Wireless failed: %s" /* the step */
#define CPL_MSG_RESULT_NO_IPHONE "No iPhone in CarPlay mode"
#define CPL_MSG_RESULT_USB_DOWN "USB is down, restart the CIC" /* the CIC's USB driver is gone */
#define CPL_MSG_RESULT_USB_REPLUG "Replug the iPhone, or restart the CIC" /* it runs, but the iPhone did not come back */
#define CPL_MSG_RESULT_PAIRING_DENIED "User denied pairing"
#define CPL_MSG_RESULT_IAP2 "CarPlay failed to start"
#define CPL_MSG_RESULT_LEFT_AIRPLAY "iPhone disconnected"
#define CPL_MSG_RESULT_NO_AIRPLAY_WL "iPhone did not connect (Wi-Fi)"
#define CPL_MSG_RESULT_NO_AIRPLAY_USB "iPhone did not connect (USB)"
#define CPL_MSG_RESULT_STOPPED "Stopped"
#define CPL_MSG_RESULT_ENDED "Session ended"

#endif
