/* tslint:disable */
/* eslint-disable */
export const memory: WebAssembly.Memory;
export const __wbg_gba_free: (a: number, b: number) => void;
export const gba_audio: (a: number) => [number, number];
export const gba_frame: (a: number) => void;
export const gba_frame_buffer: (a: number) => [number, number];
export const gba_game_code: (a: number) => [number, number];
export const gba_load_state: (a: number, b: number, c: number) => [number, number];
export const gba_new: (a: number, b: number, c: number, d: number, e: number) => [number, number, number];
export const gba_read: (a: number, b: number, c: number) => [number, number];
export const gba_registers: (a: number) => [number, number];
export const gba_sample_rate: (a: number) => number;
export const gba_save_state: (a: number) => [number, number, number, number];
export const gba_set_keep_audio: (a: number, b: number) => void;
export const gba_set_keys: (a: number, b: number) => void;
export const gba_set_trace: (a: number, b: number) => void;
export const gba_skip_bios: (a: number) => void;
export const gba_stall_event: (a: number) => [number, number];
export const gba_stalled: (a: number) => number;
export const gba_title: (a: number) => [number, number];
export const gba_trace: (a: number) => [number, number];
export const gba_write: (a: number, b: number, c: number, d: number) => void;
export const __wbindgen_externrefs: WebAssembly.Table;
export const __wbindgen_free: (a: number, b: number, c: number) => void;
export const __wbindgen_malloc: (a: number, b: number) => number;
export const __externref_table_dealloc: (a: number) => void;
export const __wbindgen_start: () => void;
