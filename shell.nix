{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  packages = with pkgs; [
    platformio
    stlink
    openocd
    minicom
    (pkgs.python3.withPackages (ps: with ps; [
      pyserial
    ]))
  ];

  shellHook = ''
    export PLATFORMIO_CORE_DIR="$HOME/.cache/platformio"
    echo "STM32 PlatformIO environment loaded (cache: $PLATFORMIO_CORE_DIR)"

    echo -e "\nOn WSL (Admininstrative PowerShell):"
    echo "- Run: 'usbipd list'"
    echo "- Run: 'usbipd attach --wsl --busid <YOUR-BUSID>'"
  '';
}
