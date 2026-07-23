import matrix8x8
from machine import Pin, SPI
from micropython import const
import time
import faces
from faces import *


crash = 0x00
normal = 0x01

POINTER_PIN = 19
MIDDEL_PIN = 18
RING_PIN = 5
INDEX_PIN = 17

IRQ_INDEX = const(0x01)
IRQ_POINTER = const(0x02)
IRQ_MIDDEL = const(0x04)
IRQ_RING = const(0x08)

# Arduino-like interrupt modes.
LOW = "LOW"
CHANGE = "CHANGE"
RISING = "RISING"
FALLING = "FALLING"
HIGH = "HIGH"

# Variable used by match-case in loop().
face_case = normal
interrupt_mask = 0
last_interrupt_name = ""
IRQ_DEBOUNCE_MS = 150



MOUTH_LEFT = 4
EYE_LEFT = 2
NOSE_LEFT = 1
NOSE_RIGHT = 1
EYE_RIGHT = 2
MOUTH_RIGHT = 4

NUM_DEVICES = MOUTH_LEFT + EYE_LEFT + NOSE_LEFT + NOSE_RIGHT + EYE_RIGHT + MOUTH_RIGHT

ALL = [MOUTH_LEFT, EYE_LEFT, NOSE_LEFT, NOSE_RIGHT, EYE_RIGHT, MOUTH_RIGHT] # Order in wich the parts are physically connected to the SPI bus. (DO NOT CHANGE)
# Horizontal flip only (left-to-right), no top-to-bottom flip.
Flipped = [False, True, True, False, False, True]
CS_PIN = 22

spi = SPI(
    2,
    baudrate=10_000_000,
    polarity=0,
    phase=0,
    sck=Pin(23),
    mosi=Pin(21),
    miso=Pin(16)
)

cs = Pin(CS_PIN, Pin.OUT)
index_button = Pin(INDEX_PIN, Pin.IN, Pin.PULL_UP)
pointer_button = Pin(POINTER_PIN, Pin.IN, Pin.PULL_UP)
middel_button = Pin(MIDDEL_PIN, Pin.IN, Pin.PULL_UP)
ring_button = Pin(RING_PIN, Pin.IN, Pin.PULL_UP)

_pin_by_number = {
    INDEX_PIN: index_button,
    POINTER_PIN: pointer_button,
    MIDDEL_PIN: middel_button,
    RING_PIN: ring_button,
}

_pins_by_name = {
    "index": index_button,
    "pointer": pointer_button,
    "middel": middel_button,
    "ring": ring_button,
}

_irq_latched = {
    "index": False,
    "pointer": False,
    "middel": False,
    "ring": False,
}

_irq_last_ms = {
    "index": 0,
    "pointer": 0,
    "middel": 0,
    "ring": 0,
}

_irq_handlers = {}


def digitalPinToInterrupt(pin):
    return pin


def _resolve_pin(pin_or_interrupt):
    if isinstance(pin_or_interrupt, Pin):
        return pin_or_interrupt

    pin_obj = _pin_by_number.get(pin_or_interrupt)
    if pin_obj is None:
        raise ValueError("No Pin object registered for pin {}".format(pin_or_interrupt))
    return pin_obj


def _mode_to_trigger(mode):
    if isinstance(mode, int):
        return mode

    mode_name = str(mode).upper()
    if mode_name == FALLING:
        return Pin.IRQ_FALLING
    if mode_name == RISING:
        return Pin.IRQ_RISING
    if mode_name == CHANGE:
        return Pin.IRQ_FALLING | Pin.IRQ_RISING
    if mode_name == LOW:
        return getattr(Pin, "IRQ_LOW_LEVEL", Pin.IRQ_FALLING)
    if mode_name == HIGH:
        return getattr(Pin, "IRQ_HIGH_LEVEL", Pin.IRQ_RISING)
    raise ValueError("Unsupported interrupt mode: {}".format(mode))


def _wrap_isr(isr):
    try:
        argcount = isr.__code__.co_argcount
    except AttributeError:
        argcount = 1

    if argcount == 0:
        def handler(pin):
            isr()
    else:
        def handler(pin):
            isr(pin)

    return handler


def attachInterrupt(pin_or_interrupt, isr, mode):
    pin_obj = _resolve_pin(pin_or_interrupt)
    handler = _wrap_isr(isr)
    pin_obj.irq(trigger=_mode_to_trigger(mode), handler=handler)
    _irq_handlers[pin_obj] = handler


def detachInterrupt(pin_or_interrupt):
    pin_obj = _resolve_pin(pin_or_interrupt)
    pin_obj.irq(handler=None)
    if pin_obj in _irq_handlers:
        del _irq_handlers[pin_obj]

face = matrix8x8.create_all(spi, cs, ALL, Flipped)

DISPLAY_WIDTH = NUM_DEVICES * 8


def set_brightness_all(value):
    for part in face:
        part.brightness(value)


def clear_all():
    for part in face:
        part.fill(0)
        part.show()


def _trigger_once(name, irq_bit, pin=None):
    global interrupt_mask

    now = time.ticks_ms()
    if time.ticks_diff(now, _irq_last_ms[name]) < IRQ_DEBOUNCE_MS:
        return

    if _irq_latched[name]:
        return

    _irq_last_ms[name] = now
    _irq_latched[name] = True
    print(name)
    interrupt_mask |= irq_bit


def _index_irq(pin=None):
    _trigger_once("index", IRQ_INDEX, pin)


def _pointer_irq(pin=None):
    _trigger_once("pointer", IRQ_POINTER, pin)


def _middel_irq(pin=None):
    _trigger_once("middel", IRQ_MIDDEL, pin)


def _ring_irq(pin=None):
    _trigger_once("ring", IRQ_RING, pin)


def _rearm_interrupts_on_release():
    # With PULL_UP, released state is high (1). Rearm only after release.
    for name, pin_obj in _pins_by_name.items():
        if pin_obj.value() == 1:
            _irq_latched[name] = False


def _consume_interrupts():
    global interrupt_mask
    mask = interrupt_mask
    interrupt_mask = 0
    return mask


def _mask_has_interrupt(mask):
    return mask != 0


def _mask_to_name(mask):
    if mask & IRQ_INDEX:
        return "index"
    if mask & IRQ_POINTER:
        return "pointer"
    if mask & IRQ_MIDDEL:
        return "middel"
    if mask & IRQ_RING:
        return "ring"
    return ""


def sleep_interruptible(seconds, check_interval=0.01):
    end_time = time.ticks_add(time.ticks_ms(), int(seconds * 1000))
    while interrupt_mask == 0 and time.ticks_diff(end_time, time.ticks_ms()) > 0:
        time.sleep(check_interval)


attachInterrupt(digitalPinToInterrupt(INDEX_PIN), _index_irq, FALLING)
attachInterrupt(digitalPinToInterrupt(POINTER_PIN), _pointer_irq, FALLING)
attachInterrupt(digitalPinToInterrupt(MIDDEL_PIN), _middel_irq, FALLING)
attachInterrupt(digitalPinToInterrupt(RING_PIN), _ring_irq, FALLING)

# Save current layouts into editable temp layouts (per physical part).
temp_mouth_left = [row[:] for row in DEFAULT_MOUTH_8x32]
temp_eye_left = [row[:] for row in DEFAULT_EYE_8x16]
temp_nose_left = [row[:] for row in DEFAULT_NOSE_8x8]
temp_nose_right = [row[:] for row in DEFAULT_NOSE_8x8]
temp_eye_right = [row[:] for row in DEFAULT_EYE_8x16]
temp_mouth_right = [row[:] for row in DEFAULT_MOUTH_8x32]

temp_layouts = [
    temp_mouth_left,
    temp_eye_left,
    temp_nose_left,
    temp_nose_right,
    temp_eye_right,
    temp_mouth_right,
]

def change_matrix(face_index, new_layout):
        if not 0 <= face_index < len(temp_layouts):
            raise ValueError("face_index out of range")

        if len(new_layout) != 8:
            raise ValueError("new_layout must have 8 rows")

        width = ALL[face_index] * 8
        for row in new_layout:
            if len(row) != width:
                raise ValueError("each row must match part width")

        temp_layouts[face_index] = [row[:] for row in new_layout]


def _flip_upside_down(layout):
    return [row[:] for row in layout[::-1]]

def draw():
    for index, (part, layout) in enumerate(zip(face, temp_layouts)):
        if index in (0, 5):
            matrix8x8.write_matrix(part, _flip_upside_down(layout))
        else:
            matrix8x8.write_matrix(part, layout)

    matrix8x8.show_all(face)

def blink():
    blink_state = 0
    if face_case == normal:
        while blink_state < len(blink_steps_normal) and interrupt_mask == 0:
            change_matrix(1, blink_steps_normal[blink_state])
            change_matrix(4, blink_steps_normal[blink_state])
            draw()
            sleep_interruptible(0.1)
            blink_state += 1

def loop():
    global face_case, last_interrupt_name
    while True:
        _rearm_interrupts_on_release()
        irq_mask = _consume_interrupts()
        if _mask_has_interrupt(irq_mask):
            last_interrupt_name = _mask_to_name(irq_mask)
            face_case = crash

        if face_case == normal:
            change_matrix(0, normal_mouth_8x32)
            change_matrix(1, normal_eye_8x16)
            change_matrix(2, normal_nose_8x8)
            change_matrix(3, normal_nose_8x8)
            change_matrix(4, normal_eye_8x16)
            change_matrix(5, normal_mouth_8x32)
            blink()
            sleep_interruptible(2)
        elif face_case == crash:
            change_matrix(0, DEFAULT_MOUTH_8x32)
            change_matrix(1, DEFAULT_EYE_8x16)
            change_matrix(2, DEFAULT_NOSE_8x8)
            change_matrix(3, DEFAULT_NOSE_8x8)
            change_matrix(4, DEFAULT_EYE_8x16)
            change_matrix(5, DEFAULT_MOUTH_8x32)
            draw()
            sleep_interruptible(0.05)
draw()
loop()