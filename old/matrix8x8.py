from micropython import const
import framebuf

_NOOP = const(0)
_DIGIT0 = const(1)
_DECODEMODE = const(9)
_INTENSITY = const(10)
_SCANLIMIT = const(11)
_SHUTDOWN = const(12)
_DISPLAYTEST = const(15)


def _reverse_bits_8(value):
    value = ((value & 0xF0) >> 4) | ((value & 0x0F) << 4)
    value = ((value & 0xCC) >> 2) | ((value & 0x33) << 2)
    value = ((value & 0xAA) >> 1) | ((value & 0x55) << 1)
    return value

class FacePart_create:
    def __init__(self, spi, cs, num, flip, total_devices, start_index):
        self.spi = spi
        self.cs = cs
        self.cs.init(cs.OUT, value=1)

        self.num = num
        self.flipped = bool(flip)
        self.total_devices = total_devices
        self.start_index = start_index
        self.end_index = start_index + num
        self.buffer = bytearray(8 * num)

        # FIX: correct orientation
        fb = framebuf.FrameBuffer(
            self.buffer,
            8 * num,
            8,
            framebuf.MONO_HMSB
        )
        self.framebuf = fb

        self.fill = fb.fill
        self.pixel = fb.pixel
        self.hline = fb.hline
        self.vline = fb.vline
        self.line = fb.line
        self.rect = fb.rect
        self.fill_rect = fb.fill_rect
        self.text = fb.text
        self.scroll = fb.scroll
        self.blit = fb.blit

        self.init()

    def _write(self, command, data):
        self.cs(0)
        for module_index in range(self.total_devices):
            if self.start_index <= module_index < self.end_index:
                self.spi.write(bytearray([command, data]))
            else:
                self.spi.write(bytearray([_NOOP, 0]))
        self.cs(1)
    
    def init(self):
        for cmd, data in (
            (_SHUTDOWN, 0),
            (_DISPLAYTEST, 0),
            (_SCANLIMIT, 7),
            (_DECODEMODE, 0),
            (_SHUTDOWN, 1),
        ):
            self._write(cmd, data)

    def brightness(self, value):
        if not 0 <= value <= 15:
            raise ValueError("Brightness 0–15")
        self._write(_INTENSITY, value)

    def show(self):
        for y in range(8):
            self.cs(0)
            for module_index in range(self.total_devices):
                if self.start_index <= module_index < self.end_index:
                    local_index = module_index - self.start_index

                    if self.flipped:
                        source_module = self.num - 1 - local_index
                        data = self.buffer[y * self.num + source_module]
                        data = _reverse_bits_8(data)
                    else:
                        source_module = local_index
                        data = self.buffer[y * self.num + source_module]

                    self.spi.write(bytearray([_DIGIT0 + y, data]))
                else:
                    self.spi.write(bytearray([_NOOP, 0]))
            self.cs(1)
        
    def clear(self):
        self.fill(0)
        self.show()
    
    def flip(self):
        # Toggle flip mode for this part, then render with the new orientation.
        self.flipped = not self.flipped
        self.show()



def create_all(spi, cs, all, fliped):
    total_devices = sum(all)
    start_index = 0
    parts = []
    for part_num, flip in zip(all, fliped):
        parts.append(
            FacePart_create(
                spi,
                cs,
                part_num,
                flip,
                total_devices,
                start_index,
            )
        )
        start_index += part_num
    return parts

def draw_matrix(part, matrix):
    for y, row in enumerate(matrix):
        for x, value in enumerate(row):
            part.pixel(x, y, value)
    part.show()


def write_matrix(part, matrix):
    for y, row in enumerate(matrix):
        for x, value in enumerate(row):
            part.pixel(x, y, value)


def show_all(parts):
    if not parts:
        return

    first = parts[0]
    spi = first.spi
    cs = first.cs
    total_devices = first.total_devices

    for y in range(8):
        cs(0)
        for module_index in range(total_devices):
            selected = None
            for part in parts:
                if part.start_index <= module_index < part.end_index:
                    selected = part
                    break

            if selected is None:
                spi.write(bytearray([_NOOP, 0]))
                continue

            local_index = module_index - selected.start_index
            if selected.flipped:
                source_module = selected.num - 1 - local_index
                data = selected.buffer[y * selected.num + source_module]
                data = _reverse_bits_8(data)
            else:
                source_module = local_index
                data = selected.buffer[y * selected.num + source_module]

            spi.write(bytearray([_DIGIT0 + y, data]))

        cs(1)