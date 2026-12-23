#!/bin/bash
set -eu
k="$HOME/.local/share/PengVIn/current/source/crates/rico/src/keyboard_events.rs"
t=$(mktemp -d)
# Compile the installed PengVIn parser in isolation. Make dropped rules fatal.
{
echo 'struct Line{key:u32}
const PARTIAL_PRESS:(&str,&str)=("PARTIAL_PRESS","Insert");'
sed -n '175,265p;284,294p;301,303p;317,319p;437,475p;525,573p;612,695p;948,952p' "$k" |sed -E 's/tracing::warn!\(.*\)/panic!("invalid or dropped key")/'
cat <<'RS'
fn main(){
 let text=std::fs::read_to_string(std::env::args().nth(1).unwrap()).unwrap();
 let swapped_input=text.contains("INPUT_SELECT_NEXT_WHEEL = E!");
 let (switch,use_item)=if swapped_input{(69,82)}else{(82,69)};
 let swapped=text.replace("SELECT_NEXT_WHEEL = R!", "SELECT_NEXT_WHEEL = E!").replace("0xca856cec = E if","0xca856cec = R if");
 let other=parse_key_binds_file(&swapped,&[]);
 for id in [0x7bf44e8b,0x77e56fb3]{assert_eq!(other.condition(other.keys(id)[0]).unwrap().0,69);}
 assert_eq!(other.condition(other.keys(0xca856cec)[1]).unwrap().0,82);
 let p=parse_key_binds_file(&text,&[]);
 let real=|k:u32|p.condition(k).map_or(k,|c|c.0);
 let list=|id|p.keys(id).iter().copied().map(real).collect::<Vec<_>>();
 assert_eq!(list(0x16b3b441),vec![9,49,50,51,52]);
 assert_eq!(list(0x7bf44e8b),vec![switch]);
 assert_eq!(list(0x77e56fb3),vec![switch]);
 assert_eq!(list(0xca856cec),vec![82,use_item]);
 assert_eq!(list(0x69cf4b1f),vec![129]);
 assert_eq!(list(0x7e8db55c),vec![130]);
 assert_eq!(list(0xb8cf12de),if text.contains("AUDIO_SELECTION_PREV = Tab if RICO_RADIO_WHEEL_OPEN"){vec![9]}else{vec![9,81]});
 assert!(p.keys(0xb8cf12de).iter().any(|k|p.condition(*k).unwrap().2.contains(&(IF_MARK|u64::from(joaat("RICO_RADIO_WHEEL_OPEN"))))));
 assert_eq!(list(0x46493f28),vec![69]);
 assert_eq!(list(0x4f86f46),vec![81]);
 assert_eq!(list(0x34f3142),vec![69]);
 assert_eq!(list(0x7b247722),vec![71]);
 assert_eq!(list(joaat("INPUT_ENTER")),vec![70]);
 assert_eq!(list(joaat("INPUT_MAP_MENU_RIGHT")),vec![39]);
 assert_eq!(list(joaat("INPUT_MAP_MENU_CANCEL")),vec![27,77,37]);
 let toggle=joaat("INPUT_SPECIAL_ABILITY");
 let exit=joaat("INPUT_SPECIAL_ABILITY_EXIT");
 let action=joaat("INPUT_SPECIAL_ABILITY_ACTION");
 assert_eq!(list(action),vec![0x14]);
 let rule=p.condition(p.keys(action)[0]).unwrap();
 assert!(rule.2.contains(&u64::from(exit)));
 assert!(rule.2.contains(&u64::from(joaat("INPUT_MAP_MENU_OPTION"))));
 for id in [toggle,exit]{
  assert_eq!(p.keys(id).len(),1);
  let guard=p.condition(p.keys(id)[0]).unwrap();
  assert_ne!(guard.0,0xa0);
  assert!(guard.2.contains(&(IF_MARK|u64::from(toggle))) && guard.2.contains(&u64::from(toggle)));
 }
 assert!(list(joaat("INPUT_SPRINT")).contains(&0xa0));
 let equip=p.condition(p.keys(0xca856cec)[1]).unwrap();
 assert_eq!(equip.2[0],IF_MARK|u64::from(joaat("RICO_WEAPON_WHEEL_OPEN")));
 assert_eq!(list(joaat("INPUT_MAP")),vec![77,112]);
 assert!(!p.buttons.contains(&(77,joaat("INPUT_MAP"))));
 assert!(!p.buttons.contains(&(13,joaat("INPUT_GAME_MENU_ACCEPT"))));
 assert!(p.conditions.iter().all(|c|c.0!=77));
 for b in b"WASD"{assert!(p.actions(*b as u32).is_empty());}
 println!("PengVIn profile OK, {} records, {} of {} stand-ins",p.count(),p.conditions.len(),STAND_INS);
}
RS
} > "$t/check.rs"
rustc +stable -A unreachable_code --edition 2024 "$t/check.rs" -o "$t/check"
"$t/check" "$1"
