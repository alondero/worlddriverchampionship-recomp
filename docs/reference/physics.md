# Race physics

One car is a rigid body on four sprung wheels, integrated from forces in SI
units. The code is recovered in the sources below and runs on the game thread.
`src/car_dynamics.h` names the fields of the dynamics object at `+0xBA4` in a
car record and states their types and units.

| Source | Contents |
| --- | --- |
| `src/game_car_step.cpp` | One step of a car, wall hits inside it, and results for drawing and sound |
| `src/game_car_forces.cpp` | Springs, dampers, drag, downforce, and the state derivative |
| `src/game_tires.cpp` | Slip, grip, tire forces, and wheel acceleration |
| `src/game_integrator.cpp` | Euler, second-order, and fourth-order methods |
| `src/game_engine.cpp` | Torque curve, clutch, gears, and rev limiter |
| `src/game_steering.cpp` | Lock by speed and countersteering |
| `src/game_ground_contact.cpp` | Track polygon under each wheel, and bottoming out |
| `src/game_wall_contact.cpp` | Wall contact tests and rebounds |
| `src/game_wall_window.cpp` | Which walls are near enough to test |
| `src/game_car_contact.cpp` | Contacts between cars |
| `src/game_vector.cpp` | The vector and matrix routines all of these share with the renderer |

`src/game_drivetrain.cpp` turns a player's controls into torque and steering
before the step. The car setup in `src/game_car_setup.cpp` loads a model's
handling. The sample driver `func_8000A5A0` and computer drivers are not
recovered yet.

## A sample

`func_8000A5A0` runs four steps of a quarter sample for a player's car, and one
whole step for a car whose `+0xAC8` is nonzero. Each step (`func_800194F0`):

1. derives the rate of change of 16 floats: position, roll, pitch, yaw, world
   velocity, angular velocity about the car's axes, and four wheel speeds;
2. integrates them. Automatic selection would take the fourth-order method below
   20 ms, but the ROM's initial setting is the second-order one;
3. when the car touches a wall at the end, halves the step until the last free
   moment is known to 5 ms, rebounds there, and integrates the rest. After 11
   hits in one step the car is moved towards the middle of the track;
4. limits roll and pitch to 22.5 degrees, velocity to 150 m/s per axis and
   angular velocity to 30 rad/s, and bounces wheels pressed beyond 0.11 m.

## Walls and other cars

A car tests only the walls of track from 10 m behind it to 10 m ahead, at most
50 of them. `func_8001C52C` keeps that window up to date each sample.

After all cars have moved, `func_8001DEA0` tests every pair. Cars are boxes of
4.44 by 1.99 by 2 m, whatever the model. Overlapping boxes get one contact
point, the average corner of the overlap seen from above, and a horizontal
impulse there. The bounce keeps 2% of the closing speed, and 0.1% above 75 m/s.
Touching cars are also pushed apart when they separate at less than 1.1 m/s, or
0.1 m/s when both are moving.

## Tires

Slip ratio and side slip, each times its stiffness, combine into one demand
divided by the available grip (friction times load). The force rises as a cubic
up to a demand of 3 and stays at the available grip beyond. Friction is the
axle's grip times the surface's: 0.7 on surface 0, 0.97 on surface 1, and 1
otherwise. Brakes and engine torque act on the wheels' own rotation, so
wheelspin and locking follow from the same slip.

## Original behavior worth knowing

These are kept on purpose:

- Euler angle rates leave out two cosines of the roll angle. The error is small
  at the roll angles a car reaches.
- The constant 120 N rolling resistance ignores the direction of travel.
- Skid strength means to need both wheels of an axle on the ground, but the
  second test reads the wrong byte.
- Below idle speed the engine gives the torque it has at 6000 rpm, which makes
  pulling away easy.

## Verification

The tests `wdc_physics_oracle_0` to `_3` run every function in these sources
against the ROM's own instructions (`tests/oracle/oracle.cpp`): the same calls
with the same arguments, then the same memory and results, on inputs the oracle
finds itself. They need the ROM and compare single functions. Some code
after the last return of four vector routines has no caller and is not
recovered; `src/game_vector.cpp` lists it.

`scenarios/race-physics.json` drives a practice race through the player. The
recovered and the translated physics gave the same peak displacement, 289.12
world units, to within the 0.01 that two runs of one build differ by.
