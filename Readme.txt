======================================================================
 WinKeyM - Windows Activation Manager
 Version 1.0
 Developer: ExEintel
======================================================================

DESCRIPTION:
  WinKeyM is a console utility for checking, installing, and removing
  Windows activation. It requires administrator privileges.

SYSTEM REQUIREMENTS:
  - Windows 7 / 8 / 10 / 11
  - Administrator rights (requested automatically via UAC)
  - slmgr.vbs (built-in Windows component)

USAGE:
  WinKeyM.exe [options]

COMMANDS:

  WinKeyM.exe -i
    Show program information and command list.

  WinKeyM.exe -a -i
    Check if Windows is activated.
    - Green text: activated
    - Red text:   not activated

  WinKeyM.exe -a
    Prompt for a product key and activate Windows.

  WinKeyM.exe -a <product_key>
    Activate Windows with the specified product key directly.
    Example: WinKeyM.exe -a XXXXX-XXXXX-XXXXX-XXXXX-XXXXX

  WinKeyM.exe -a kill
    Remove the Windows product key and deactivate the system.
    A confirmation prompt will be shown before proceeding.

  WinKeyM.exe -i -type
    Show the activation type:
    0 - No activation
    1 - Retail / OEM product key
    2 - Digital license (hardware-bound)
    3 - Digital license (Microsoft account)

  WinKeyM.exe -i key
    Show the installed Windows product key.
    If Windows is not activated, displays "invalid os activation".

EXIT CODES:
  0 - Success

NOTES:
  - The program automatically requests administrator rights via UAC.
  - All activation operations use slmgr.vbs (Windows Software Licensing).
  - Registry paths used:
    HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\
        SoftwareProtectionPlatform\ActivationStatus
    HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\
        SoftwareProtectionPlatform\ProductKey

======================================================================
