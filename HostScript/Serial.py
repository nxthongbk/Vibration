#!/usr/bin/env python
import sys
try:
    import serial
except ImportError:
    print("pyserial not found. Installing...")
    import subprocess
    subprocess.check_call([sys.executable, "-m", "pip", "install", "pyserial"])
    import serial
import serial.tools.list_ports
import time
import traceback

from threading import Thread
from threading import Lock

from PrintLog import *

# lock for Serial send/received
_lock = Lock()
# if send function is invoked, receive function should be called next
_send_wait_read = False
_urc_str = ""
_urc_cb = {}
_serial_stream = None
_stealth_mode = False
_signalMonitorEnable = False
_signalMonitorThreadHandler = None

def OpenSerial(SerialPort="COM1", Baudrate=115200, HWFlowControl=True, monitorSignals=False, stealth=False):
    global _serial_stream
    global _signalMonitorEnable
    global _signalMonitorThreadHandler
    global _stealth_mode
    _stealth_mode = stealth
    if _stealth_mode:
        monitorSignals = False
    if _serial_stream != None:
        try:
            PrintLog(PaintStr("Close existing port: ") + PaintStr(_serial_stream.port, "yellow"))
            _serial_stream.close()
            _serial_stream = None
        except Exception as err:
            PrintLog(PaintStr("Failed to close existing Serial Port. Error: " + str(err), "red"))
            traceback.print_exc()
            sys.exit(-1)
        pass
    try:
        PrintLog(PaintStr("Serial: Open ") + PaintStr(SerialPort, "green"))
        _serial_stream = serial.Serial(port=SerialPort, baudrate=Baudrate, rtscts=HWFlowControl)
        _serial_stream.flush()

        if _signalMonitorThreadHandler != None:
            if _signalMonitorThreadHandler.is_alive():
                _signalMonitorEnable = False
                _signalMonitorThreadHandler.join(10)
            _signalMonitorThreadHandler = None

        if monitorSignals:
            _signalMonitorEnable = True
            _signalMonitorThreadHandler = Thread(target=signalMonitorThread, name="SignalMonitoring")
            _signalMonitorThreadHandler.start()

        return _serial_stream
    except Exception as err:
        PrintLog(PaintStr("Failed to open Serial Port. Error: " + str(err), "red"))
        traceback.print_exc()
        sys.exit(-1)
    pass

def CloseSerial():
    global _serial_stream
    global _signalMonitorEnable
    global _signalMonitorThreadHandler
    if _serial_stream != None and _serial_stream.isOpen():
        try:
            if _signalMonitorThreadHandler != None:
                if _signalMonitorThreadHandler.is_alive():
                    _signalMonitorEnable = False
                    _signalMonitorThreadHandler.join(10)
                _signalMonitorThreadHandler = None

            PrintLog(PaintStr("Serial: Close ") + PaintStr(_serial_stream.port, "green"))
            _serial_stream.close()
        except Exception as err:
            PrintLog(PaintStr("Failed to close existing Serial Port. Error: " + str(err), "red"))
            traceback.print_exc()
            sys.exit(-1)
        pass
    _serial_stream = None
    pass

def _urc_inspect(msg, print_result=True):
    global _urc_str
    _urc_str += msg.decode('utf-8')
    # _urc_str += msg
    if _urc_str.endswith("\r") or _urc_str.endswith("\n"):
        lines = _urc_str.split("\r\n")
        for line in lines:
            line = line.replace("\r", "").replace("\n","")
            if line.startswith("+") and ":" in line:
                if print_result:
                    PrintLog(PaintStr("URC?: ") + PaintStr(line, "yellow"))
                # +URC: xxx
                urc = line.split(":")[0]
                if urc in _urc_cb:
                    _urc_cb[urc](line)
                    pass
                pass
            pass
        _urc_str = ""
        pass
    pass

def send(cmd, raw_mode = False, encode=True, wait_read=True):
    global _send_wait_read
    while wait_read:
        with _lock:
            if _send_wait_read == False:
                break
            PrintLog(PaintStr("COMMAND: ") + PaintStr("ERROR: Request Read Before Send", "red"))
            pass
        time.sleep(1)
        pass

    with _lock:
        if raw_mode == False:
            # pass
            if not (cmd.endswith("\r") or cmd.endswith("\n")):
                cmd += "\r\n"
        if encode:
            encoded_data = cmd.encode('utf-8')
        if not _stealth_mode:
            PrintLog(PaintStr("COMMAND: ") + PaintStr(str(encoded_data), "purple"))
        _serial_stream.write(encoded_data)
        _serial_stream.flush()
        _send_wait_read = wait_read
        pass
    pass

def waitMsg(expected_msg, timeout = 1, decode=True, show_on_read=False, print_result=True):
    global _send_wait_read
    if _stealth_mode:
        print_result = False
        show_on_read = False
    with _lock:
        start_time = time.time()
        recv_data = None
        found = False
        decoded_data = ""
        while time.time() - start_time <= timeout:
            avail_bytes = _serial_stream.inWaiting()
            if avail_bytes > 0:
                data = _serial_stream.read(avail_bytes)
                if recv_data == None:
                    recv_data = data
                else:
                    recv_data = recv_data + data
                decoded_data = recv_data.decode('utf-8')
                try:
                    _urc_inspect(data, print_result)
                except UnicodeDecodeError:
                    # Bypass un-decoded data
                    pass
                if show_on_read:
                    PrintLog(PaintStr("RX_DUMP: ") + PaintStr(str(data), "cyan"))
                    pass
                # Do comparision only if same type
                if type(expected_msg) == type(decoded_data):
                    if expected_msg in decoded_data:
                        found = True
                        break
                    pass
                else:
                    PrintLog(PaintStr("TYPE NOT MATCH: %s vs %s" % (str(type(expected_msg)), str(type(decoded_data)))))
                # TODO: proceed for unexpected message?
            else:
                time.sleep(0.01)
        if print_result:
            if found:
                PrintLog(PaintStr("WAIT: ") +
                        PaintStr(str(expected_msg).replace("\r","\\r").replace("\n","\\n"), "green") +
                        PaintStr(" ==> ") +
                        PaintStr("Found", "blue"))
                PrintLog("===========================================================================")
            else:
                PrintLog(PaintStr("WAIT: ") +
                        PaintStr(str(expected_msg).replace("\r","\\r").replace("\n","\\n"), "green") +
                        PaintStr(" ==> ") +
                        PaintStr("Not Found", "red"))
                PrintLog(PaintStr("RECV: ") + PaintStr(str(recv_data), "cyan"))
                PrintLog("===========================================================================")
                pass
        _send_wait_read = False
        pass

    return (found, decoded_data)

def delayMs(time_ms):
    if not _stealth_mode:
        PrintLog(PaintStr("DELAY_MS: ") + PaintStr("%d,%03d" % (time_ms / 1000, time_ms % 1000), "yellow"))
    time.sleep(time_ms / 1000)

def waitAT(timeout=30):
    while timeout > 0:
        send('AT')
        (found, _) = waitMsg('OK', 1)
        if found:
            return True
        timeout -= 1
    return False

def serialSignalsSet(DTR=True, RTS=True):
    getColor = lambda x: "green" if x else "red"
    signalValue = lambda x: "HIGH" if x else "LOW "

    _serial_stream.dtr = DTR
    _serial_stream.rts = RTS

    PrintLog(PaintStr("Serial: Set DTR=%s RTS=%s" % (
        PaintStr(signalValue(DTR), getColor(DTR)),
        PaintStr(signalValue(RTS), getColor(RTS)),
    )))
    time.sleep(0.01)

def serialSignalsStatus():
    getColor = lambda x: "green" if x else "red"
    signalValue = lambda x: "HIGH" if x else "LOW "

    CTS = _serial_stream.cts
    DSR = _serial_stream.dsr
    DCD = _serial_stream.cd
    RI = _serial_stream.ri

    PrintLog(PaintStr("Serial: Signals Status CTS=%s DSR=%s DCD=%s RI=%s" % (
        PaintStr(signalValue(CTS), getColor(CTS)),
        PaintStr(signalValue(DSR), getColor(DSR)),
        PaintStr(signalValue(DCD), getColor(DCD)),
        PaintStr(signalValue(RI), getColor(RI)),
    )))

    return (CTS, DSR, DCD, RI)

def signalMonitorThread():
    getColor = lambda x: "green" if x else "red"
    signalValue = lambda x: "High" if x else "Low"

    SleepTime = 0.001
    lastCTS = _serial_stream.getCTS()
    lastDSR = _serial_stream.getDSR()
    lastDCD = _serial_stream.getCD()
    lastRI = _serial_stream.getRI()
    # lastDTR = _serial_stream.dtr
    # lastRTS = _serial_stream.rts

    PrintLog(PaintStr("Serial: Start Serial Signals monitoring"))

    while _signalMonitorEnable:
        updateList = []
        needMoreCheck = True
        while needMoreCheck:
            needMoreCheck = False
            while lastCTS != _serial_stream.getCTS():
                updateList.append(("CTS", lastCTS, not lastCTS))
                lastCTS = _serial_stream.cts
                needMoreCheck = True
            while lastDSR != _serial_stream.getDSR():
                updateList.append(("DSR", lastDSR, not lastDSR))
                lastDSR = _serial_stream.dsr
                needMoreCheck = True
            while lastDCD != _serial_stream.getCD():
                updateList.append(("DCD", lastDCD, not lastDCD))
                lastDCD = _serial_stream.cd
                needMoreCheck = True
            while lastRI != _serial_stream.getRI():
                updateList.append(("RI", lastRI, not lastRI))
                lastRI = _serial_stream.ri
                needMoreCheck = True

        for (name, old, new) in updateList:
            PrintLog(PaintStr('Serial: Signal "%s" changed %s -> %s' % (
                PaintStr(name, "blue"),
                PaintStr(signalValue(old), getColor(old)),
                PaintStr(signalValue(new), getColor(new)),
            )))
            pass

        if len(updateList) == 0:
            time.sleep(SleepTime)
        else:
            PrintLog(PaintStr("Serial: Signals Status CTS=%s DSR=%s DCD=%s RI=%s" % (
                PaintStr(signalValue(lastCTS), getColor(lastCTS)),
                PaintStr(signalValue(lastDSR), getColor(lastDSR)),
                PaintStr(signalValue(lastDCD), getColor(lastDCD)),
                PaintStr(signalValue(lastRI), getColor(lastRI)),
            )))
        pass

    PrintLog(PaintStr("Serial: Stop Serial Signals monitoring"))
