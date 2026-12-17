# Robotic Piano Hands

**Murdoch University | ENG252 | Electrical Engineering | 2026**  
Embedded systems · Motion control · Robotics · Industrial automation

**Team:** Corey Scott-Lobmiller, Thomas Arentz and Liam Jones

![Final six-finger CAD assembly](images/cad/final-carriage-front.png)

*Final six-finger carriage — original team CAD render, not a prototype photograph.*

## Project overview

Robotic Piano Hands is an electromechanical system designed to physically play music on a Yamaha PSR-E353 keyboard without permanently modifying the instrument. A belt-driven carriage carries six independently controlled solenoid-operated fingers across 36 accessible white keys. Two ESP32 controllers coordinate carriage positioning, finger actuation and musical timing through RS-485 communication.

The original two-hand concept evolved into a single moving six-finger assembly to reduce mechanical complexity and the number of actuators and control outputs required.

## My contribution

My assigned responsibilities were control and communication, song processing, code development, software testing and debugging. My main focus was the embedded software and control-system aspects, including song scheduling, dynamic carriage positioning and the Wi-Fi song-selection interface. Programming, construction, troubleshooting and testing were collaborative activities across the team.
## Physical Prototype and Demonstration

![Robotic Piano Hands Prototype](images/robotic-piano-prototype.jpg)

The completed physical prototype integrates a six-finger
solenoid-actuated mechanism, linear motion system,
ESP32 controllers and RS-485 communication.

### Demonstration Video

[Watch the physical prototype demonstration](images/robotic-piano-demonstration.mp4)


## Technical specifications

| Parameter | Specification |
| --- | --- |
| Microcontrollers | 2 × ESP32 |
| Communication | RS-485, 9600 baud |
| Drive | NEMA 17 stepper motor, GT2 timing belt |
| Actuation | 6 pull-type solenoids with elastic return |
| Keyboard coverage | 36 white keys, 31 legal carriage positions |
| White-key pitch | Approximately 23.4 mm |
| Motion calibration | Approximately 21.93 steps/mm (513 steps per key) |
| Configured maximum speed | 10,000 steps/s |
| Configured acceleration | 8,000 steps/s² |
| Minimum finger hold / release interval | 100 ms / 50 ms |
| Positioning | Open-loop stepper control with homing |
| Operator interface | Local Wi-Fi webpage and Serial Monitor |
| Protective functions | Limit switches, movement timeouts and STOP input |

## Mechanical design and CAD development

The team developed the finger mechanisms and linear carriage in Autodesk Fusion 360. The design progressed through three finger versions to a six-finger assembly, supported by a bearing-guided rail and GT2 belt drive. Lateral finger movement was addressed using spacers during assembly.

| First concept | Revised mechanism | Third iteration |
| --- | --- | --- |
| ![V1](images/cad/finger-v1-perspective.png) | ![V2](images/cad/finger-v2-rear.png) | ![V3](images/cad/finger-v3-front.png) |

[View all 14 CAD renders](docs/mechanical-design.md), including side views, final carriage, rail components, wheel mount guide and belt locking plate. These are rendered images, not editable CAD/STL files.

## System architecture and electrical design

The supervisory ESP32 handles song selection, note scheduling and carriage motion. A second ESP32 controls the six solenoid outputs. The electrical architecture integrates the stepper driver, switching channels, power supply and operator inputs.

![Original electrical system diagram](images/electrical-system.png)

*Original project wiring concept; not a verified as-built schematic or installation drawing.*

## Embedded control and state logic

The supervisory controller progresses through idle, homing, movement, note timing, command transmission and response handling. The actuator controller progresses through ready, pressing, holding, releasing and reporting states. The original diagram identifies retry and stop paths; the supplied master implementation instead stops on BUSY or reply timeout.

![Dual ESP32 control state diagram](images/control-state-diagram.png)

*Original control-state diagram showing the two controllers and their RS-485 interaction.*

### Dynamic leading-finger positioning

The six-finger mechanism can cover only six consecutive white keys at a time. To reduce unnecessary movement, the lookahead algorithm evaluates legal carriage positions when the next event falls outside the current range. It selects the position that accommodates the longest consecutive sequence of upcoming events, breaking ties first by total notes in the consecutive run and then by shorter carriage travel.

This approach was developed to improve sequencing efficiency without requiring a dedicated actuator for every key.

### RS-485 communication

The supervisory controller sends an event identifier, a six-bit finger mask and a hold duration:

```text
PLAY,eventNumber,fingerMask,holdTime
```

The actuator controller reports `ACCEPTED`, `DONE`, `ALREADY_DONE` or `BUSY`. The event identifier helps manage repeated commands, while the bitmask enables individual or simultaneous finger activation.

### Motion calibration

The nominal step count per white-key interval is calculated from measured key spacing and calibrated motor steps per millimetre:

```text
23.4 mm × 21.93 steps/mm ≈ 513 steps per white key
```

Targets are calculated relative to the home position. This is open-loop control: the calculation does not establish measured positioning accuracy or eliminate missed-step errors.

## Project planning and development

The project timeline was revised following the change from two hands to a single moving hand. It covers research, mechanical and electrical design, programming, manufacture, assembly, integration, testing and documentation.

![Original 12-week project Gantt chart](images/project-timeline.png)

*Revised project schedule; the chart represents planning and progress at the time it was prepared, rather than a verified record of final completion dates.*

## Testing and outcomes

The final report (30 October 2026) records a working integrated prototype that successfully played three recognisable songs using physical key presses. Tests were performed in stages before full integration.

| Test / milestone | Reported outcome | Evidence |
| --- | --- | --- |
| Initial homing and calibration | Established home reference and calibrated motor steps per millimetre | [Homing test video](https://youtube.com/shorts/zuaLgmLoV5g) |
| Integrated playback, trial 16 | First successful integration of motion, timing and finger activation, using fixed carriage positions for He's a Pirate | [Proof-of-concept video](https://youtube.com/shorts/NzdfbMI1n2Q?feature=share) |
| Dynamic positioning | The Godfather and Somewhere Over the Rainbow played with the leading-finger algorithm | Final report, Results and Testing |
| Carriage travel | No missed steps or adjacent-key contact observed during the reported travel test | Final report, System Performance and Analysis |
| Busy-state communication | BUSY response observed in deliberate communication test | Final presentation script |

The prototype was restricted to white keys; some notes were substituted, repeated or omitted. No quantitative positioning-error distribution, playback-accuracy percentage or long-run reliability measurements are claimed. Video links are reproduced from the team's final report and have not been independently verified.

## Challenges and lessons learned

- Stepper-driver damage during development highlighted the importance of current limits and component documentation.
- Homing-switch reliability affected calibration over longer distances.
- Finger lateral movement was reduced using spacers.
- Minimum solenoid activation time was incorporated to improve key-press consistency.
- Event identifiers and response handling addressed skipped or repeated commands.
- Testing individual subsystems before integration proved essential.

## Source code

[Master controller](firmware/master_controller/master_controller.ino) · [Finger controller](firmware/finger_controller/finger_controller.ino) · [Firmware notes and limitations](firmware/README.md)

The sketches are based on the supplied Appendix B source text. PDF formatting was cleaned, credentials replaced, and original music schedules substituted with illustrative test events (with corresponding operator-facing test labels) for public sharing. Neither sketch has been compiled or hardware-tested as packaged. Verify against the original Arduino project files before use.

## Limitations and future improvements

- Extend the mechanism to black keys.
- Introduce position feedback to detect missed steps and improve repeatability.
- Refine actuator drivers and finger response consistency.
- Support automatic MIDI importing and expand the playable repertoire.
- Collect quantitative positioning, timing and reliability test data.

## Skills demonstrated

- Embedded programming in C/C++ and ESP32-based control
- Serial communication and distributed controller architecture
- Motion planning, sequencing and state-based control
- Stepper motor and solenoid integration
- Wi-Fi operator interfaces and fault-handling logic
- Engineering design iteration, project planning and team integration

## Project evidence

The repository includes the original electrical diagram, state diagram, Gantt chart, 14 CAD renders, Appendix B firmware and links to two demonstration videos documented in the final report. Original prototype photographs, native CAD files and verified buildable Arduino sketches remain valuable additions. The marked university report and presentations are not redistributed here.

*University group project. Shared design material is credited to the project team. No open-source licence is granted by this portfolio.*
