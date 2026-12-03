<div>
  <h1 align="center">Shaky Bird</h1>
  <p align="center">An adaptation of the arcade game Flappy Bird for the STM32 microcontroller with motion controls.</p>
</div>

<br />

## About The Project

Our project, Shaky Bird, implements an adaptation of the
arcade game Flappy Bird for the STM32 microcontroller. <br/>
The board acts as a handheld motion controller where physical
movements trigger the bird’s jump. Motion is captured by
reading the onboard accelerometer via an I2C sensor interface,
and processed through a Kalman filter to handle sensor noise.
System concurrency is managed by an RTOS, using threads
for sensor sampling, game logic, rendering, and audio. The
game is displayed as animated ASCII graphics, using ANSI
escape codes sent to a computer terminal over UART, while
game audio is output via the DAC speaker.

This project was built in the context of the <em>ECSE444 - Microprocessors</em> course at McGill University, taught by Prof. Zeljko Zilic by:
* Cyrus Fung
* Yue han Li
* Rayyan Lodhi
* Qiuyu Huang

## Features

The project includes the implementation of the following features:
* CMSIS DSP
* NN DAC Speaker
* I2C Sensor (Accelerometer)
* Kalman filter for raw data processing
* FreeRTOS OS for threading
* UART for display

See [./docs/implementation.md](./docs/implementation.md) for a full description of the implementation details and algorithms used.
See [./docs/architecture.md](./docs/architecture.md) for the project setup via STM32CubeMX.

## Installation

See [./docs/build.md](./docs/build.md).

## License

Distributed under the MIT License. See `LICENSE` for more information.
