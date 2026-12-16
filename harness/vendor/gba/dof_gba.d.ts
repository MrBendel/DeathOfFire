/* tslint:disable */
/* eslint-disable */

export class Gba {
    free(): void;
    [Symbol.dispose](): void;
    /**
     * Interleaved stereo samples produced since the last call.
     */
    audio(): Int16Array;
    /**
     * Run one video frame (280,896 cycles).
     */
    frame(): void;
    /**
     * The last frame as RGBA bytes (240 x 160 x 4).
     */
    frame_buffer(): Uint8Array;
    game_code(): string;
    /**
     * Load a state from save_state() (an uncompressed one is accepted too).
     */
    load_state(bytes: Uint8Array | number[]): void;
    /**
     * bios: 16 KiB BIOS image, rom: cartridge, sample_rate: audio output rate in Hz.
     */
    constructor(bios: Uint8Array | number[], rom: Uint8Array | number[], sample_rate: number);
    /**
     * Read memory through the bus (EWRAM 0x02000000, IWRAM 0x03000000, SRAM 0x0E000000...).
     */
    read(addr: number, len: number): Uint8Array;
    /**
     * r0..r15 then CPSR (17 words).
     */
    registers(): Uint32Array;
    sample_rate(): number;
    /**
     * Save state, deflate-compressed (level 1: fast, ~30 KB).
     */
    save_state(): Uint8Array;
    /**
     * Keep audio samples for audio() instead of dropping them each frame.
     */
    set_keep_audio(keep: boolean): void;
    /**
     * Buttons held, 1 = pressed. Bits: A B SELECT START RIGHT LEFT UP DOWN R L.
     */
    set_keys(mask: number): void;
    /**
     * Start recording the last `len` executed instructions (0 stops).
     */
    set_trace(len: number): void;
    /**
     * Jump straight to the cartridge, as if the BIOS intro had finished.
     */
    skip_bios(): void;
    /**
     * DOF: which scheduler event spun, if that is why the frame stalled.
     */
    stall_event(): string;
    /**
     * DOF: true once a frame failed to finish (the emulator stopped instead of hanging).
     */
    stalled(): boolean;
    title(): string;
    /**
     * Recorded trace as [pc, cpsr, r13, r14] per instruction, oldest first.
     */
    trace(): Uint32Array;
    /**
     * Write memory through the bus, byte by byte (how SRAM is written).
     */
    write(addr: number, bytes: Uint8Array | number[]): void;
}

export type InitInput = RequestInfo | URL | Response | BufferSource | WebAssembly.Module;

export interface InitOutput {
    readonly memory: WebAssembly.Memory;
    readonly __wbg_gba_free: (a: number, b: number) => void;
    readonly gba_audio: (a: number) => [number, number];
    readonly gba_frame: (a: number) => void;
    readonly gba_frame_buffer: (a: number) => [number, number];
    readonly gba_game_code: (a: number) => [number, number];
    readonly gba_load_state: (a: number, b: number, c: number) => [number, number];
    readonly gba_new: (a: number, b: number, c: number, d: number, e: number) => [number, number, number];
    readonly gba_read: (a: number, b: number, c: number) => [number, number];
    readonly gba_registers: (a: number) => [number, number];
    readonly gba_sample_rate: (a: number) => number;
    readonly gba_save_state: (a: number) => [number, number, number, number];
    readonly gba_set_keep_audio: (a: number, b: number) => void;
    readonly gba_set_keys: (a: number, b: number) => void;
    readonly gba_set_trace: (a: number, b: number) => void;
    readonly gba_skip_bios: (a: number) => void;
    readonly gba_stall_event: (a: number) => [number, number];
    readonly gba_stalled: (a: number) => number;
    readonly gba_title: (a: number) => [number, number];
    readonly gba_trace: (a: number) => [number, number];
    readonly gba_write: (a: number, b: number, c: number, d: number) => void;
    readonly __wbindgen_externrefs: WebAssembly.Table;
    readonly __wbindgen_free: (a: number, b: number, c: number) => void;
    readonly __wbindgen_malloc: (a: number, b: number) => number;
    readonly __externref_table_dealloc: (a: number) => void;
    readonly __wbindgen_start: () => void;
}

export type SyncInitInput = BufferSource | WebAssembly.Module;

/**
 * Instantiates the given `module`, which can either be bytes or
 * a precompiled `WebAssembly.Module`.
 *
 * @param {{ module: SyncInitInput }} module - Passing `SyncInitInput` directly is deprecated.
 *
 * @returns {InitOutput}
 */
export function initSync(module: { module: SyncInitInput } | SyncInitInput): InitOutput;

/**
 * If `module_or_path` is {RequestInfo} or {URL}, makes a request and
 * for everything else, calls `WebAssembly.instantiate` directly.
 *
 * @param {{ module_or_path: InitInput | Promise<InitInput> }} module_or_path - Passing `InitInput` directly is deprecated.
 *
 * @returns {Promise<InitOutput>}
 */
export default function __wbg_init (module_or_path?: { module_or_path: InitInput | Promise<InitInput> } | InitInput | Promise<InitInput>): Promise<InitOutput>;
