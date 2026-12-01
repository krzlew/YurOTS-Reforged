object MainForm: TMainForm
  Left = 936
  Top = 216
  Width = 289
  Height = 281
  Caption = 'YurAAC 1.0'
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  OldCreateOrder = False
  Position = poDefaultPosOnly
  ShowHint = True
  PixelsPerInch = 96
  TextHeight = 13
  object ServerLabel: TLabel
    Left = 24
    Top = 16
    Width = 34
    Height = 13
    Caption = 'Server:'
  end
  object NameLabel: TLabel
    Left = 24
    Top = 80
    Width = 54
    Height = 13
    Caption = 'Char name:'
  end
  object PasswordLabel: TLabel
    Left = 24
    Top = 112
    Width = 49
    Height = 13
    Caption = 'Password:'
  end
  object SexLabel: TLabel
    Left = 24
    Top = 144
    Width = 21
    Height = 13
    Caption = 'Sex:'
  end
  object VocationLabel: TLabel
    Left = 24
    Top = 176
    Width = 45
    Height = 13
    Caption = 'Vocation:'
  end
  object AccountLabel: TLabel
    Left = 24
    Top = 48
    Width = 43
    Height = 13
    Caption = 'Account:'
  end
  object CreateButton: TButton
    Left = 80
    Top = 208
    Width = 113
    Height = 25
    Caption = 'Create account'
    TabOrder = 0
    OnClick = CreateButtonClick
  end
  object Address: TEdit
    Left = 96
    Top = 16
    Width = 97
    Height = 21
    Hint = 'Address or host'
    TabOrder = 1
    Text = '127.0.0.1'
  end
  object Name: TEdit
    Left = 96
    Top = 80
    Width = 145
    Height = 21
    Hint = 'Character'#39's name (3-20 characters, letters and spaces)'
    MaxLength = 20
    TabOrder = 2
  end
  object Password: TEdit
    Left = 96
    Top = 112
    Width = 145
    Height = 21
    Hint = 'Password (3-20 characters, letters and digits)'
    MaxLength = 20
    TabOrder = 3
  end
  object Male: TRadioButton
    Left = 96
    Top = 144
    Width = 49
    Height = 17
    Caption = 'Male'
    Checked = True
    TabOrder = 4
    TabStop = True
  end
  object Female: TRadioButton
    Left = 168
    Top = 144
    Width = 57
    Height = 17
    Caption = 'Female'
    TabOrder = 5
  end
  object Vocation: TComboBox
    Left = 96
    Top = 168
    Width = 145
    Height = 21
    Style = csDropDownList
    ItemHeight = 13
    ItemIndex = 0
    TabOrder = 6
    Text = 'Sorcerer'
    Items.Strings = (
      'Sorcerer'
      'Druid'
      'Paladin'
      'Knight')
  end
  object Port: TEdit
    Left = 200
    Top = 16
    Width = 41
    Height = 21
    Hint = 'Port'
    MaxLength = 5
    TabOrder = 7
    Text = '7171'
  end
  object Account: TEdit
    Left = 96
    Top = 48
    Width = 145
    Height = 21
    Color = cl3DLight
    Font.Charset = DEFAULT_CHARSET
    Font.Color = clWindowText
    Font.Height = -11
    Font.Name = 'MS Sans Serif'
    Font.Style = []
    ParentFont = False
    ReadOnly = True
    TabOrder = 8
  end
  object Server: TClientSocket
    Active = False
    ClientType = ctBlocking
    Port = 7171
    Left = 8
    Top = 208
  end
end
