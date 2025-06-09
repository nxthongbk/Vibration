#ifndef _FTP_H_
#define _FTP_H_

#if FTP == 1

#include "board.h"
#include <WiFiClient.h>
#include <ESP32_FTPClient.h>


class FTPClient
{
public:
    FTPClient();
    ~FTPClient();

    ESP32_FTPClient ftp;

    void setup();
    void open();
    void close();
    void sendFile(unsigned char *data, char *file_name);
};

extern class FTPClient SvFTP;

#endif //FTP

#endif //_FTP_H_