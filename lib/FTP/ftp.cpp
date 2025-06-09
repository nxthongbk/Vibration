#if FTP == 1

#include "ftp.h"

char ftp_server[]        = "ftp2.tma.com.vn";
char ftp_user[]          = "maftp";
char ftp_pass[]          = "MAftp190";

const char* ftp_path    = "Vibration_Data";

FTPClient::~FTPClient() {}

FTPClient::FTPClient() : ftp (ftp_server, ftp_user, ftp_pass, 10000, 2) {}

void FTPClient::setup()
{
    DEBUG_SERIAL("Starting FTP connection...");
    ftp.OpenConnection();
    while (!ftp.isConnected())
    {
        DEBUG_SERIAL("Wait 5s and try reconnecting...");
        my_delay_ms(5000);
        ftp.CloseConnection();
        ftp.OpenConnection();
    }
    ftp.ChangeWorkDir("/");
    ftp.MakeDir(ftp_path);
    ftp.CloseConnection();
}

void FTPClient::sendFile(unsigned char *data, char *file_name)
{
    ftp.ChangeWorkDir("/");
    ftp.ChangeWorkDir(ftp_path);
    ftp.InitFile("Type A");
    ftp.NewFile(file_name);
    ftp.WriteData(data, strlen((const char *)data));
    ftp.CloseFile();

    DEBUG_SERIAL("CSV file uploaded successfully!");
}

void FTPClient::open()
{
    ftp.OpenConnection();
}

void FTPClient::close()
{
    ftp.CloseConnection();
}

class FTPClient SvFTP;

#endif //FTP