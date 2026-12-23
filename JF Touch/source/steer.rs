// GPL-3.0-or-later. JF native_steer.rs adapted for PengVIn's digital input API.
mod stick;
use stick::{Stick,Tuning};
use std::{time::Instant,sync::Mutex};
static STATE: Mutex<(Stick,f32)> = Mutex::new((Stick::new(),0.0));
/// Whether a key that stands for `amount` of a push is down this frame: that share of the frames.
fn pulse(share: &mut f32, amount: f32) -> bool {
    if amount < 0.05 {
        *share = 0.0;
        return false;
    }
    *share += amount;
    if *share < 1.0 {
        return false;
    }
    *share -= 1.0;
    true
}
#[unsafe(no_mangle)]
pub extern "C" fn steer(active:bool, dx:i32, speed:f32)->i32 {
    let mut state=STATE.lock().unwrap_or_else(|e|e.into_inner());
    if !active {state.0.reset();state.1=0.;return 0}
    let x=state.0.mouse((dx,0),Instant::now(),&Tuning{reach:80.0/speed,..Default::default()})[0];
    if pulse(&mut state.1,x.abs()){x.signum() as i32}else{0}
}
