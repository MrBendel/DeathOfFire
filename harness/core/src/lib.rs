//! Death of Fire test harness core: a GBA emulator (RustBoyAdvance-NG) with a
//! small API for JavaScript. The same wasm runs in the browser playtest page
//! and in Node for headless runs, so recordings replay frame-for-frame in both.

use wasm_bindgen::prelude::*;

use rustboyadvance_core::prelude::*;
use rustboyadvance_utils::{Consumer, Observer};
use rustboyadvance_utils::audio::SampleConsumer;

pub const WIDTH: usize = 240;
pub const HEIGHT: usize = 160;
const STATE_MAGIC: &[u8] = b"DOFZ";

#[wasm_bindgen]
pub struct Gba {
    gba: GameBoyAdvance,
    audio: SampleConsumer,
    fb: Vec<u8>,
    sample_rate: i32,
    keep_audio: bool,
}

#[wasm_bindgen]
impl Gba {
    /// bios: 16 KiB BIOS image, rom: cartridge, sample_rate: audio output rate in Hz.
    #[wasm_bindgen(constructor)]
    pub fn new(bios: &[u8], rom: &[u8], sample_rate: i32) -> Result<Gba, JsError> {
        let (audio_device, audio) = SimpleAudioInterface::create_channel(sample_rate, None);
        let gamepak = GamepakBuilder::new()
            .take_buffer(rom.to_vec().into_boxed_slice())
            .without_backup_to_file()
            .build()
            .map_err(|e| JsError::new(&format!("bad ROM: {e:?}")))?;
        let gba = GameBoyAdvance::new(bios.to_vec().into_boxed_slice(), gamepak, audio_device);
        Ok(Gba {
            gba,
            audio,
            fb: vec![0; WIDTH * HEIGHT * 4],
            sample_rate,
            keep_audio: false,
        })
    }

    /// Jump straight to the cartridge, as if the BIOS intro had finished.
    pub fn skip_bios(&mut self) {
        self.gba.skip_bios();
    }

    /// Buttons held, 1 = pressed. Bits: A B SELECT START RIGHT LEFT UP DOWN R L.
    pub fn set_keys(&mut self, mask: u16) {
        // KEYINPUT is active-low.
        *self.gba.get_key_state_mut() = !mask & 0x03ff;
    }

    /// Run one video frame (280,896 cycles).
    pub fn frame(&mut self) {
        self.gba.frame();
        if !self.keep_audio {
            while self.audio.try_pop().is_some() {}
        }
    }

    /// The last frame as RGBA bytes (240 x 160 x 4).
    pub fn frame_buffer(&mut self) -> Vec<u8> {
        let src = self.gba.get_frame_buffer();
        for (i, c) in src.iter().enumerate() {
            let o = i * 4;
            self.fb[o] = (c >> 16) as u8;
            self.fb[o + 1] = (c >> 8) as u8;
            self.fb[o + 2] = *c as u8;
            self.fb[o + 3] = 255;
        }
        self.fb.clone()
    }

    /// Keep audio samples for audio() instead of dropping them each frame.
    pub fn set_keep_audio(&mut self, keep: bool) {
        self.keep_audio = keep;
    }

    pub fn sample_rate(&self) -> i32 {
        self.sample_rate
    }

    /// Interleaved stereo samples produced since the last call.
    pub fn audio(&mut self) -> Vec<i16> {
        let mut out = Vec::with_capacity(self.audio.occupied_len());
        while let Some(s) = self.audio.try_pop() {
            out.push(s);
        }
        out
    }

    /// Save state, deflate-compressed (level 1: fast, ~30 KB).
    pub fn save_state(&self) -> Result<Vec<u8>, JsError> {
        let raw = self
            .gba
            .save_state()
            .map_err(|e| JsError::new(&format!("save state: {e}")))?;
        let mut out = STATE_MAGIC.to_vec();
        out.extend(miniz_oxide::deflate::compress_to_vec(&raw, 1));
        Ok(out)
    }

    /// Load a state from save_state() (an uncompressed one is accepted too).
    pub fn load_state(&mut self, bytes: &[u8]) -> Result<(), JsError> {
        let raw;
        let data = if bytes.starts_with(STATE_MAGIC) {
            raw = miniz_oxide::inflate::decompress_to_vec(&bytes[STATE_MAGIC.len()..])
                .map_err(|e| JsError::new(&format!("load state: bad data ({e:?})")))?;
            &raw[..]
        } else {
            bytes
        };
        self.gba
            .restore_state(data)
            .map_err(|e| JsError::new(&format!("load state: {e}")))
    }

    /// Read memory through the bus (EWRAM 0x02000000, IWRAM 0x03000000, SRAM 0x0E000000...).
    pub fn read(&mut self, addr: u32, len: u32) -> Vec<u8> {
        let bus = &mut self.gba.cpu.bus;
        (0..len).map(|i| bus.read_8(addr.wrapping_add(i))).collect()
    }

    /// Write memory through the bus, byte by byte (how SRAM is written).
    pub fn write(&mut self, addr: u32, bytes: &[u8]) {
        let bus = &mut self.gba.cpu.bus;
        for (i, b) in bytes.iter().enumerate() {
            bus.write_8(addr.wrapping_add(i as u32), *b);
        }
    }

    /// r0..r15 then CPSR (17 words).
    pub fn registers(&self) -> Vec<u32> {
        let cpu = &self.gba.cpu;
        let mut r: Vec<u32> = (0..15).map(|i| cpu.get_reg(i)).collect();
        r.push(cpu.pc);
        r.push(cpu.cpsr.get());
        r
    }

    /// Start recording the last `len` executed instructions (0 stops).
    pub fn set_trace(&mut self, len: usize) {
        self.gba.trace_len = len;
        self.gba.trace = if len > 0 { Some(Default::default()) } else { None };
    }

    /// Recorded trace as [pc, cpsr, r13, r14] per instruction, oldest first.
    pub fn trace(&self) -> Vec<u32> {
        match &self.gba.trace {
            Some(t) => t.iter().flatten().copied().collect(),
            None => vec![],
        }
    }

    /// DOF: true once a frame failed to finish (the emulator stopped instead of hanging).
    pub fn stalled(&self) -> bool {
        self.gba.stalled
    }

    /// DOF: which scheduler event spun, if that is why the frame stalled.
    pub fn stall_event(&self) -> String {
        self.gba.stall_event.clone()
    }

    pub fn title(&self) -> String {
        self.gba.get_game_title()
    }

    pub fn game_code(&self) -> String {
        self.gba.get_game_code()
    }
}
