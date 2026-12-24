"""Frontend libretro minimo, sem janela, para testar a ROM.

Uso como biblioteca:
    r = Retro(core_path, rom_path)
    r.run(frames, buttons_p1=0, buttons_p2=0)
    r.screenshot('x.png'); r.wram() -> bytes
"""
import ctypes as C
import sys

# ids do RetroPad
B, Y, SELECT, START, UP, DOWN, LEFT, RIGHT, A, X, L, R = range(12)
def bit(*ids):
    v = 0
    for i in ids:
        v |= 1 << i
    return v

ENV_CB = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)
VIDEO_CB = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
AUDIO_CB = C.CFUNCTYPE(None, C.c_int16, C.c_int16)
AUDIO_BATCH_CB = C.CFUNCTYPE(C.c_size_t, C.POINTER(C.c_int16), C.c_size_t)
POLL_CB = C.CFUNCTYPE(None)
STATE_CB = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)


class GameInfo(C.Structure):
    _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]


class Retro:
    def __init__(self, core, rom):
        self.lib = C.CDLL(core)
        self.fmt = 0  # 0RGB1555
        self.frame = None
        self.buttons = [0, 0]
        self.audio = []
        self.keep_audio = False
        self._sysdir = C.c_char_p(b"/tmp")

        def env(cmd, data):
            if (cmd & 0xFFFF) == 10:  # SET_PIXEL_FORMAT
                self.fmt = C.cast(data, C.POINTER(C.c_int))[0]
                return True
            if cmd == 3:  # GET_CAN_DUPE
                C.cast(data, C.POINTER(C.c_bool))[0] = True
                return True
            if cmd in (9, 31):  # system / save dir
                C.cast(data, C.POINTER(C.c_char_p))[0] = self._sysdir.value
                return True
            return False

        def video(data, w, h, pitch):
            if data:
                self.frame = (C.string_at(data, pitch * h), w, h, pitch)

        def audio(l, r):
            pass

        def audio_batch(data, n):
            if self.keep_audio:
                self.audio.append(C.string_at(data, n * 4))
            return n

        def poll():
            pass

        def state(port, device, index, id_):
            if port > 1 or device != 1:
                return 0
            return 1 if (self.buttons[port] >> id_) & 1 else 0

        self._cbs = [ENV_CB(env), VIDEO_CB(video), AUDIO_CB(audio), AUDIO_BATCH_CB(audio_batch),
                     POLL_CB(poll), STATE_CB(state)]
        L = self.lib
        L.retro_set_environment(self._cbs[0])
        L.retro_init()
        L.retro_set_video_refresh(self._cbs[1])
        L.retro_set_audio_sample(self._cbs[2])
        L.retro_set_audio_sample_batch(self._cbs[3])
        L.retro_set_input_poll(self._cbs[4])
        L.retro_set_input_state(self._cbs[5])
        self.rom = open(rom, "rb").read()
        self._rombuf = C.create_string_buffer(self.rom, len(self.rom))
        gi = GameInfo(rom.encode(), C.cast(self._rombuf, C.c_void_p), len(self.rom), None)
        L.retro_load_game.restype = C.c_bool
        if not L.retro_load_game(C.byref(gi)):
            raise RuntimeError("retro_load_game falhou")
        L.retro_get_memory_data.restype = C.c_void_p
        L.retro_get_memory_size.restype = C.c_size_t
        self.frames = 0

    def run(self, n=1, p1=0, p2=0):
        self.buttons = [p1, p2]
        for _ in range(n):
            self.lib.retro_run()
            self.frames += 1

    def wram(self):
        p = self.lib.retro_get_memory_data(2)
        n = self.lib.retro_get_memory_size(2)
        return C.string_at(p, n) if p else b""

    def image(self):
        from PIL import Image
        import numpy as np
        data, w, h, pitch = self.frame
        if self.fmt == 1 or (self.fmt == 0 and pitch >= w * 4):
            a = np.frombuffer(data, dtype=np.uint32).reshape(h, pitch // 4)[:, :w]
            rgb = np.stack([(a >> 16) & 255, (a >> 8) & 255, a & 255], -1).astype(np.uint8)
        else:
            a = np.frombuffer(data, dtype=np.uint16).reshape(h, pitch // 2)[:, :w].astype(np.uint32)
            if self.fmt == 2:
                r, g, b = (a >> 11) & 31, (a >> 5) & 63, a & 31
                rgb = np.stack([r * 255 // 31, g * 255 // 63, b * 255 // 31], -1).astype(np.uint8)
            else:
                r, g, b = (a >> 10) & 31, (a >> 5) & 31, a & 31
                rgb = np.stack([r * 255 // 31, g * 255 // 31, b * 255 // 31], -1).astype(np.uint8)
        img = Image.fromarray(rgb)
        if w > 256:  # modo hi-res do core: volta para 256 de largura
            img = img.resize((256, h if h <= 239 else h // 2), Image.NEAREST)
        return img

    def screenshot(self, path, scale=2):
        img = self.image()
        img.resize((img.width * scale, img.height * scale), 0).save(path)


SNES9X = "/usr/lib/x86_64-linux-gnu/libretro/snes9x_libretro.so"
BSNES = "/usr/lib/x86_64-linux-gnu/libretro/bsnes_mercury_accuracy_libretro.so"

if __name__ == "__main__":
    r = Retro(SNES9X if len(sys.argv) < 4 else sys.argv[3], sys.argv[1])
    r.run(int(sys.argv[2]) if len(sys.argv) > 2 else 120)
    r.screenshot("/tmp/shot.png")
    print("ok", r.frames, r.fmt)


def sram(self, dados=None):
    """Le a memoria do cartucho, ou grava 'dados' no comeco dela (antes de o jogo ligar)."""
    p = self.lib.retro_get_memory_data(0)
    if dados is not None:
        C.memmove(p, dados, len(dados))
    return C.string_at(p, self.lib.retro_get_memory_size(0))

Retro.sram = sram


def poke16(self, addr, value):
    p = self.lib.retro_get_memory_data(2)
    C.memmove(p + addr, value.to_bytes(2, 'little'), 2)

Retro.poke16 = poke16


def poke8(self, addr, value):
    p = self.lib.retro_get_memory_data(2)
    C.memmove(p + addr, bytes([value]), 1)

Retro.poke8 = poke8
