# Implementation

## 1. FreeRTOS

As is recommended, the `Sysclock` is associated with `TIM6` instead of the usual `Systick`. *FreeRTOS needs a relatively low priority timer, since context switches should not interrupt interrupts.*

The system contains three main tasks, all at priority `osPriorityNormal`, and each serving 3 different purposes:
* Game logic, `256 bytes` of stack size
* Display, `512 bytes` of stack size
* Audio, `256 bytes` of stack size

The next three sections describe what each of these tasks handle.

## 2. Game logic

All game state is tracked within a struct, the `game_state` struct, with its access protected by a mutex `game_state_mutexHandle`.

```c game_logic.h
typedef struct {
    game_mode_t mode;

    // game objects
    player_t player;
    pipe_t pipes[MAX_ACTIVE_PIPES];
    uint8_t num_pipes;

    uint16_t score;
    uint16_t high_score;

    uint32_t spawn_timer; // Ticks elapsed since last pipe spawn
} game_state_t;
```

This is the main source of truth.

As the game starts, the player is spawned in. Pipes are generated and they gradually move across the screen from right to left. The player must then "flap" the bird to make the bird pass through the gaps between the pipes.

### 2.1 Game Loop

A game loop is the repeating cycle that drives a video game: it processes input, updates the game world, and displays the result.
The game loop for Shaky Bird runs the following list of steps:
* Check if the button has been pressed. If so, perform the following:
  * If the game is on the Start or Game Over menus, restart the game.
  * If the game is on the Pause menus, resume the game.
  * If the game is on the Gameplay menus, pause the game.
* If the game is in the playing mode:
  * Update the fixed-timestep physics.
  * Check for flick input. If so, update the bird's velocity.
  * Update the bird's position.
  * Update the pipes' positions.
  * Check for collision. If there is a collision, set Game Over.

### 2.2 Physics Timing Model

We separated the physics simulation rate from the rendering frame rate.
Implementation of this feature was done thanks to this [guide](https://gafferongames.com/post/fix_your_timestep/).

### 2.3 Movement

We first check if a flick input was detected. This is done by the Sensor task of the RTOS. The task sends the signal to the Logic task via a thread-safe queue. If the queue is not empty, then a flick has been detected. The Logic task then clears all entries in the queue, to disallow multiple flaps in the same frame. Finally, it updates the player's velocity, so that it bounces upwards.
Once the velocity has been updated, the player's position is updated. We implemented gravity to give the bird natural downward acceleration. As such, we update the player's velocity, cap the speed, and update the player's $y$ position, with regards to the velocity.

Afterwards, the pipes are updated. We move each pipe to the left by 1 tile. If the left-most pipe is off the screen, then we can remove it from the array of pipes. Then, for each pipe, we check whether the player has passed it. If so, then we increment the player's score.
Finally, we update the game tick counter. If it passes the constant `PIPE_SPAWN_INTERVAL_TICKS`, then we create spawn a new pipe with a random gap $y$ position and random gap height.

### 2.4 Collision

In order to check for collisions, for every pipe, the engine first checks whether there is horizontal overlap between the bird and the pipe:
```c
bool horizontal_overlap = (bird_x_right >= pipe_x_left) && (bird_x_left <= pipe_x_right);
```
Then, it checks whether the bird has hit the top or bottom pipes.
```c
bool hit_top = (bird_y_top < pipe->gap_y);
bool hit_bottom = (bird_y_bottom >= pipe->gap_y + pipe->gap_height);
if (hit_top || hit_bottom) { return true; }
```

The pipe's width is counted as the largest width of the pipe, including the lip of the pipe. This does not impact gameplay as if the player is already above or below the lip of the pipe, there is no time to recover. This simplifies the collision algorithm, as the pipe is simply represented with a rectangular hitbox.
Additionally, the bird has a 3x2 hitbox, rather than a 4x2 hitbox, as the bird's tail does not count.

## 3. Display

The game is rendered by a terminal. The game sends information of what to display through UART. The terminal handles the provided VT100/ANSI escape sequences received through the serial port.
The display task first retrieves the size of the terminal by sending `\033[999;999H\033[6n`, which sets the position of the cursor to $x = 999$ and $y = 999$. The cursor is snapped back to the bottom-right corner of the terminal. It then asks for the cursor's position. Thus, we can retrieve the size of the terminal screen.
This size is used to position the game's display to the center of the terminal screen.
Afterwards, the terminal is cleared, the cursor is reset to the top-left position, and is hidden.
Then, the display loop is started. The Display task gets the game state by locking the mutex `game_state_mutexHandle` and copying the `game_state_t` struct.
It then checks for changes in the mode. If there has been a change or the player is currently playing, then display the first frame of the new game mode or continue displaying the gameplay.
The game frame is represented as a 2D array of characters. We modify this frame before converting the frame to VT100/ANSI escape codes to send via UART.
All screens are rendered by drawing predefined sprites/assets/ASCII art, writing strings to the screen, and drawing the border.
In order to transform the frame to VT100/ANSI escape codes, we compare the new/current frame with the previous frame. If a character has been changed, the escape code is generated to only update that position on the screen. Once enough codes are accumulated, they are sent via UART to the screen.

## 4. Detecting Jumps

Jumps are detected with the help of the **accelerometer**, and its signal is processed with a **Kalman filter** for raw data processing.
We poll the accelerometer for the board's raw coordinates and smooth the signal using a Kalman filter to eliminate high-frequency sensor noise. When the filtered $z$-axis acceleration crosses a predefined threshold, the system registers the upward flick and triggers a bird jump.

```c
// Kalman filter implementation
static sb_error_t kalman(kalman_state *self, float measurement) {
    if (!isfinite(measurement) || !is_kstate_finite(self)) {
        return SB_OVERFLOW;
    }
    float new_p = self->p + self->q;
    float denominator = new_p + self->r;
    if (denominator == 0.0f) { return SB_ZERO_DIVISON; }
    float new_k = new_p / denominator;
    float new_x = self->x + new_k * (measurement - self->x);
    new_p = (1 - new_k) * new_p;

    if (!isfinite(new_x) || !isfinite(new_p) || !isfinite(new_k)) {
        return SB_OVERFLOW;
    }
    self->p = new_p;
    self->x = new_x;
    self->k = new_k;
    return SB_OK;
}
```

## 5. Audio

Sound effects exist for actions, such as the bird flapping, clearing a pipe, or hitting a pipe/going out of bounds.

These sounds are generated by a sine wave using the `CMSIS-DSP` library function `arm_sin_f32` for performance. Each note's soundwave is stored in an array, which is then passed through DAC and to the DMA. Notes play through the speaker.

Since all audio is called by the game logic, and there is no background music, there is not much of a need to have a specific FreeRTOS Task for audio. Initially, we had one, but after consideration we have decided to remove it for simplicity.
