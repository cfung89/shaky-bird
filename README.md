<a id="readme-top"></a>


<!-- PROJECT LOGO -->
<br />
<div align="center">
  <a href="https://github.com/cfung89/shaky-bird">
  </a>

<h3 align="center">Shaky Bird</h3>

  <p align="center">
    Adaptation of the arcade game Flappy Bird for the STM32 microcontroller, using handheld motion to trigger the bird's jump. 
    <!-- <br />
    <a href="https://github.com/cfung89/shaky-bird"><strong>Explore the docs »</strong></a>
    <br />
    <br />
    <a href="https://github.com/cfung89/shaky-bird">View Demo</a>
    &middot;
    <a href="https://github.com/cfung89/shaky-bird/issues/new?labels=bug&template=bug-report---.md">Report Bug</a>
    &middot;
    <a href="https://github.com/cfung89/shaky-bird/issues/new?labels=enhancement&template=feature-request---.md">Request Feature</a> -->
  </p>
</div>

<br />


<!-- TABLE OF CONTENTS -->
<details>
  <summary>Table of Contents</summary>
  <ol>
    <li>
      <a href="#about-the-project">About The Project</a>
      <ul>
        <li><a href="#built-with">Built With</a></li>
      </ul>
    </li>
    <li>
      <a href="#getting-started">Getting Started</a>
      <ul>
        <li><a href="#prerequisites">Prerequisites</a></li>
        <li><a href="#installation">Installation</a></li>
      </ul>
    </li>
    <li>
      <a href="#architecture">Architecture</a>
    </li>
    <li>
      <a href="#features">Features</a>
    </li>
    <li><a href="#license">License</a></li>
  </ol>
</details>



<!-- ABOUT THE PROJECT -->
## About The Project

Our project, Shaky Bird, implements an adaptation of the
arcade game Flappy Bird for the STM32 microcontroller. <br/><br/>
The board acts as a handheld motion controller where physical
movements trigger the bird’s jump. Motion is captured by
reading the onboard accelerometer via an I2C sensor interface,
and processed through a Kalman filter to handle sensor noise.
System concurrency is managed by an RTOS, using threads
for sensor sampling, game logic, rendering, and audio. The
game is displayed as animated ASCII graphics, using ANSI
escape codes sent to a computer terminal over UART, while
game audio is output via the DAC speaker.

Built by:

* Cyrus Fung
* Yue han Li
* Rayyan Lodhi
* Qiuyu Huang

... in the context of the <em>ECSE444 - Microprocessors</em> course at McGill University, taught by Prof. Zeljko Zilic.

<p align="right">(<a href="#readme-top">back to top</a>)</p>



### Built With
* B-L4S5I-IOT01A board
* STM32CubeIde 2.2.0
* STM32CubeMX 6.18.1
* CMSIS-DSP library
* C

<p align="right">(<a href="#readme-top">back to top</a>)</p>


<!-- GETTING STARTED -->
## Getting Started

To get a copy up and running on your local machine, please follow these steps.

### Prerequisites


This project runs on <b>STM32CubeIDE Version: 2.2.0, Build: 29186_20260626_0934 (UTC)</b>. If needed, use <b>STM32CubeMX version 6.18.1</b> to generate the required code.

https://www.st.com/en/development-tools/stm32cubeide.html

https://www.st.com/en/development-tools/stm32cubemx.html

To display terminal output, please install `minicom`.

```sh
# For Arch Linux:
sudo pacman -S minicom
```

### Installation

1. Clone the repo.

   ```sh
   git clone https://github.com/cfung89/shaky-bird.git
   ```

2. Open STM32CubeIDE, go to File > STM32Cube Project Create/Import

<img width="411" height="121" alt="image" src="https://github.com/user-attachments/assets/0b201466-21ad-4e49-99ab-5cfe4605cb04" />

3. Select Import STM32 Project > STM32CubeMX/STM32CubeIDE Project

<img width="612" height="433" alt="image" src="https://github.com/user-attachments/assets/d25bb24a-ad25-4697-9fc8-14bce62d89d1" />

4. Click on "Directory" and select the project root directory. If you cloned from the GitHub repository, the project root would be shaky-bird/shaky-bird.
5. Click on "Finish".
6. Run the build once to check if everything is in order.


<p align="right">(<a href="#readme-top">back to top</a>)</p>


<!-- ROADMAP -->
## Architecture
### SYS

Since we are using RTOS, the Sysclock is now associated with `TIM6` instead of the usual Systick.

### DAC
The system has only one DAC channel output configured, which is `OUT1` connected to pin `PA4`.
**WARNING: If you need to add a second DAC channel, `OUT2` channel's pin `PA5` is currently taken by `LED2`. Find another way.**

### FREERTOS
The system contains 5 tasks. The total heap size for the RTOS is `4000 bytes`.

#### DisplayTask

TODO: add description

* Priority: `osPriorityNormal`
* Stack size: `128 bytes`
* Entry function: `DisplayTaskStart`

#### SensorTask

TODO: add description

* Priority: `osPriorityNormal`
* Stack size: `128 bytes`
* Entry function: `SensorTaskStart`

#### AudioTask

TODO: add description

* Priority: `osPriorityNormal`
* Stack size: `128 bytes`
* Entry function: `AudioTaskStart`

#### ErrorTask

TODO: add description

* Priority: `osPriorityNormal`
* Stack size: `128 bytes`
* Entry function: `ErrorTaskStart`

#### LogicTask

TODO: add description

* Priority: `osPriorityNormal`
* Stack size: `128 bytes`
* Entry function: `LogicTaskStart`

### GPIO
The system has 2 outputs and 1 input.

* Pin PA5: LED2. GPIO mode: Output push-pull
* Pin PB14: LED1. GPIO mode: Output push-pull
* Pin PC13: User button. GPIO mode: External Interrupt.

NVIC is enabled.

### I2C2
I2C is enabled. Parameter settings should be the default settings generated by STM32CubeMX.

### NVIC
Currently, the system contains 2 interrupts: from `TIM2` period elapsed and from a button press.

### Timers
The system currently uses 2 timers.

* `TIM2` is used for general purpose global interrupts.
* `TIM6` is used as the Sysclock.

### USART
The system uses Asynchronous USART.
* Baud rate: `115200 Bits/s`
* Word length: `8 Bits (including parity)`

<p align="right">(<a href="#readme-top">back to top</a>)</p>

<!-- go into detail about each implemented feature -->
## Features

<p align="right">(<a href="#readme-top">back to top</a>)</p>


<!-- LICENSE -->
## License

Distributed under the MIT License. See `LICENSE.txt` for more information.

<p align="right">(<a href="#readme-top">back to top</a>)</p>
