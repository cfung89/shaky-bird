# Quick start

## Prerequisites

This project used the following hardware during implementation:
* B-L4S5I-IOT01A board
* Breadboard
* 165 Ohm resistor
* AST-1732MR-R Speaker

This project was built with:
* [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)
  * Version: 2.2.0
  * Build: 29186_20260626_0934 (UTC)
* [STM32CubeMX](https://www.st.com/en/development-tools/stm32cubemx.html)
  * Version 6.18.1

To view the game and handle interactive keyboard input, you need a terminal program capable handling VT100/ANSI escape sequences, such as [minicom](https://github.com/Distrotech/minicom).

## Installation

1. Clone the repo.
```bash
git clone https://github.com/cfung89/shaky-bird.git
```

2. Open STM32CubeIDE, go to File > STM32Cube Project Create/Import

<img width="411" height="121" alt="image" src="https://github.com/user-attachments/assets/0b201466-21ad-4e49-99ab-5cfe4605cb04" />

3. Select Import STM32 Project > STM32CubeMX/STM32CubeIDE Project

<img width="612" height="433" alt="image" src="https://github.com/user-attachments/assets/d25bb24a-ad25-4697-9fc8-14bce62d89d1" />

4. Click on "Directory" and select the project root directory. If you cloned from the GitHub repository, the project root would be shaky-bird/shaky-bird.
5. Click on "Finish".
6. Run the build once to check if everything is in order.

## Alternative Method

Build the project using [PlatformIO](https://platformio.org/install).

If you are running on `NixOS` or have `nix-shell` installed, run `nix-shell`.
