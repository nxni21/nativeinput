use std::sync::atomic::{AtomicBool, AtomicU32, AtomicU64, AtomicUsize, Ordering};
#[path = "../steer.rs"]
mod drive;
mod phone;
#[repr(C)]
struct Regs {
    rcx: u64,
    rdx: u64,
    r8: u64,
    r9: u64,
}
unsafe extern "C" {
    #[cfg(not(test))]
    fn read_title(at: u64, dst: *mut u8, len: usize) -> bool;
    fn attach(
        slot: usize,
        at: usize,
        signature: *const u8,
        n: usize,
        callback: unsafe extern "win64" fn(*mut Regs),
    ) -> bool;
}
#[unsafe(no_mangle)]
extern "C" fn setup_phone(base: usize) -> bool {
    BASE.store(base, Ordering::Release);
    phone::set_touch(true);
    phone::set_colour(0x53f3d3);
    phone::set_opacity(0.9);
    unsafe { phone::install(base) }
}
#[unsafe(no_mangle)]
extern "C" fn watch(on: bool) -> bool {
    phone::set_out(on);
    phone::cursor()
}
#[unsafe(no_mangle)]
extern "C" fn finger(x: i32, y: i32, step: i32, down: bool, start: bool, wheel: i32) -> i32 {
    if start {
        phone::press()
    }
    if wheel != 0 {
        phone::wheel(wheel.signum())
    }
    let [h, v] = phone::steer((x, y), step, down).unwrap_or_default();
    if phone::tapped() {
        return 13;
    }
    let a = phone::arrows();
    if a > 0 {
        38
    } else if a < 0 {
        40
    } else if h < 0 {
        37
    } else if h > 0 {
        39
    } else if v < 0 {
        38
    } else if v > 0 {
        40
    } else {
        0
    }
}
static BASE: AtomicUsize = AtomicUsize::new(0);
fn now_us() -> u64 {
    static START: std::sync::OnceLock<std::time::Instant> = std::sync::OnceLock::new();
    START
        .get_or_init(std::time::Instant::now)
        .elapsed()
        .as_micros() as u64
        + 1
}

fn ptr_ok(at: u64) -> bool {
    at >= 0x1_0000 && (at >> 47) == 0 && (at & 3) == 0
}
const FWUI_GET_BOUNDS: usize = 0x0108_abf0;
const FWUI_GET_BOUNDS_PROLOGUE: [u8; 8] = [0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x40, 0x48];
const FWUI_CTRL_SET_TARGET: usize = 0x0232_f300;
const FWUI_CTRL_SET_TARGET_PROLOGUE: [u8; 8] = [0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54];
#[repr(C, align(16))]
#[derive(Clone, Copy, Default)]
struct Vec4([f32; 4]);
unsafe fn widget_bounds(base: usize, w: u64) -> Option<[f32; 4]> {
    let mut rect = Vec4::default();
    // SAFETY: a live widget; the prologue checked.
    unsafe {
        let get: unsafe extern "win64" fn(u64, *mut [f32; 4]) =
            std::mem::transmute(base + FWUI_GET_BOUNDS);
        get(w, &mut rect.0);
    }
    (rect.0.iter().all(|v| v.is_finite()) && rect.0[2] > 1e-4 && rect.0[3] > 1e-4).then_some(rect.0)
}
#[cfg(test)]
unsafe fn read_title(at: u64, p: *mut u8, n: usize) -> bool {
    use std::os::unix::fs::FileExt;
    std::fs::File::open("/proc/self/mem")
        .unwrap()
        .read_exact_at(unsafe { std::slice::from_raw_parts_mut(p, n) }, at)
        .is_ok()
}

mod gym;
#[unsafe(no_mangle)]
extern "C" fn lift_force(grip: bool, dy: i32, reach: i32) -> f32 {
    static MACHINE: std::sync::Mutex<gym::Gym> = std::sync::Mutex::new(gym::Gym::new());
    let mut g = MACHINE.lock().unwrap_or_else(|e| e.into_inner());
    if !grip {
        g.reset();
        return 0.0;
    }
    let force = g.step(
        dy,
        &gym::Tuning {
            reach: reach as f32,
            ..Default::default()
        },
    );
    POSITION.store(g.offset().to_bits(), std::sync::atomic::Ordering::Relaxed);
    force
}
static POSITION: std::sync::atomic::AtomicU32 = std::sync::atomic::AtomicU32::new(0);
#[unsafe(no_mangle)]
extern "C" fn lift_position() -> f32 {
    f32::from_bits(POSITION.load(std::sync::atomic::Ordering::Relaxed))
}
#[unsafe(no_mangle)]
extern "C" fn phone_dot(rgb: u32, opacity: i32) {
    phone::set_colour(rgb);
    phone::set_opacity(opacity as f32 / 100.);
}
