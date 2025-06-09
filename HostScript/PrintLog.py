#!/usr/bin/env python
import os
import datetime
import threading
import traceback

_print_lock = threading.Lock()

_log_stream = None

_log_file_path = ""

def PaintStr(msg, color="white"):
    return msg

def OpenLog(LogName="MyLog", LogPath="Logs"):
    global _log_file_path
    global _log_stream
    try:
        with _print_lock:

            if _log_stream != None:
                PrintLog(PaintStr("LOG_TOOL: ") + PaintStr(_log_file_path + " was initialized", "red"))
                return

            if not os.path.exists(LogPath):
                os.mkdir(LogPath)

            _log_file_path = LogPath
            _log_file_path += "/%s_" % (LogName)
            _log_file_path += datetime.datetime.now().strftime('%d%m%Y_%H%M%S')
            _log_file_path += ".log"

            _log_stream = open(_log_file_path, "w+")
            pass
        PrintLog(PaintStr("LOG_TOOL: ") + PaintStr(_log_file_path, "green") + PaintStr(" is ready"))
    except Exception as err:
        print(err)
        traceback.print_exc()
        pass
    pass

def CloseLog():
    global _log_file_path
    global _log_stream
    try:
        PrintLog(PaintStr("LOG_TOOL: Close ") + PaintStr(_log_file_path, "green"))
        with _print_lock:
            if _log_stream != None:
                _log_stream.close()

            _log_stream = None

            _log_file_path = ""

            pass
        pass

    except Exception as err:
        print(err)
        traceback.print_exc()
        pass
    pass

def PrintLog(msg):
    with _print_lock:
        now = datetime.datetime.now()
        msg = str(now) + " " + msg
        file_msg = msg
        file_msg = file_msg + "\n"
        if _log_stream != None:
            _log_stream.write(file_msg)
            _log_stream.flush()
            print(msg)
        else:
            print(file_msg)
            pass
        pass
    pass
