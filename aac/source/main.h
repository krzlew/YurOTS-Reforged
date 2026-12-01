//---------------------------------------------------------------------------

#ifndef mainH
#define mainH
//---------------------------------------------------------------------------
#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <ScktComp.hpp>
//---------------------------------------------------------------------------
class TMainForm : public TForm
{
__published:	// IDE-managed Components
        TButton *CreateButton;
    TEdit *Address;
        TEdit *Name;
        TEdit *Password;
    TLabel *ServerLabel;
    TLabel *NameLabel;
    TLabel *PasswordLabel;
    TLabel *SexLabel;
    TLabel *VocationLabel;
        TRadioButton *Male;
        TRadioButton *Female;
        TComboBox *Vocation;
    TClientSocket *Server;
    TEdit *Port;
    TLabel *AccountLabel;
    TEdit *Account;
        void __fastcall CreateButtonClick(TObject *Sender);
private:	// User declarations
public:		// User declarations
        __fastcall TMainForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TMainForm *MainForm;
//---------------------------------------------------------------------------
#endif
