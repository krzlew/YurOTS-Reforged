//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop

#include "main.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TMainForm *MainForm;
//---------------------------------------------------------------------------
__fastcall TMainForm::TMainForm(TComponent* Owner)
        : TForm(Owner)
{
    Application->HintHidePause = 5000;
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::CreateButtonClick(TObject *Sender)
{
    char response[512];
    Cursor = crHourGlass;

    try
    {       // build request message
        AnsiString data = Name->Text + ',' + Password->Text + ',' +
            (Male->Checked? '1' : '0') + ',' + AnsiString(Vocation->ItemIndex+1);

        int messageLen = data.Length() + 2;     // 2 bytes for protocol id
        int packetLen = messageLen + 2;         // 2 bytes for string length

            // build request packet
        char packet[64] = {messageLen, 0x00, 0xAC, 0xFF};
        strcpy(packet+4, data.c_str());

            // connect to server
        Server->Host = Address->Text;
        Server->Port = Port->Text.ToIntDef(7171);
        Server->Open();

            // send request and receive response
        TWinSocketStream* stream = new TWinSocketStream(Server->Socket, 3000);
        stream->Write(packet, packetLen);
        int count = stream->Read(response, sizeof(response));

            // clean up
        delete stream;
        Server->Close();

        if (count > 0)   // inform user about result
        {
            response[count] = '\0';
            AnsiString res(response+4);
            AnsiString acc = res.SubString(res.LastDelimiter(" ")+1, 10);
            
            if (acc.ToIntDef(0) > 0)
                Account->Text = acc;
            else
                Account->Text = "";

            Application->MessageBoxA(res.c_str(), "Response", MB_OK);
        }
        else
            Application->MessageBoxA("Server is not responding", "Error", MB_OK);
    }
    catch (Exception& e)
    {
        Application->MessageBoxA(e.Message.c_str(), "Error", MB_OK|MB_ICONERROR);
        if (Server->Active)
            Server->Close();
    }
    Cursor = crDefault;
}
//---------------------------------------------------------------------------
