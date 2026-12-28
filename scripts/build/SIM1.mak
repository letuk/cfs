TARGET=SIM1
IMAGE=SIM1.sim
SOURCE=..\..\src\sim\SIM1
LDFLAGS=/dll /entry:DllMain@12 /base:0x22000000
LIBS=msvcrt.lib kernel32.lib

# Use a linker thunk for DisableThreadLibraryCalls, the only kernel32 import.
MODULE_FLAGS=/D_KERNEL32_

# Preserve the order of the original comparison link.
OBJECTS= \
    entry.obj \
    angles.obj \
    tables.obj \
    velocity.obj \
    state.obj \
    fuel.obj \
    tanks.obj \
    engine.obj \
    dynamics.obj \
    attitude.obj \
    position.obj \
    airflow.obj \
    airspeed.obj \
    airdata.obj \
    configuration.obj \
    thrust.obj \
    mass.obj \
    timestep.obj \
    aerodynamics.obj \
    lift.obj \
    scales.obj \
    moments.obj \
    coefficients.obj \
    controls.obj \
    surfaces.obj \
    gear.obj \
    feedback.obj \
    engine_controls.obj \
    propeller.obj \
    instruments.obj \
    combustion.obj \
    piston.obj \
    ground.obj \
    contact.obj \
    friction.obj \
    limits.obj \
    flight_instruments.obj \
    supply.obj \
    actuators.obj \
    controller.obj \
    throttle.obj \
    lateral.obj \
    vertical.obj \
    modes.obj \
    guidance.obj \
    landing.obj \
    autopilot.obj \
    notifications.obj \
    rotor_controls.obj \
    rotor_forces.obj \
    tail_rotor.obj \
    main_rotor.obj \
    rotor.obj \
    frame.obj \
    persistence.obj \
    variables.obj \
    reset.obj \
    air_file.obj \
    records.obj \
    contact_records.obj \
    linkage.obj \
    transfers.obj \
    events.obj \
    systems.obj \
    activation.obj \
    turbulence.obj \
    electrical.obj \
    turbine.obj \
    legacy.obj \
    legacy_piston.obj \
    periodic.obj \
    lifecycle.obj

!include ..\..\scripts\build\common.mak
