// CRC-32 bit by bit (as crc.lane) over 10,000,000 bytes, byte i = i % 251.
fn crc32_after(crc: u32, byte: u8) -> u32 {
    let mut v = crc ^ byte as u32;
    for _ in 0..8 {
        v = if v & 1 == 1 { (v >> 1) ^ 0xedb8_8320 } else { v >> 1 };
    }
    v
}
fn main() {
    let mut crc = 0xffff_ffffu32;
    for i in 0..10_000_000u32 {
        crc = crc32_after(crc, (i % 251) as u8);
    }
    println!("{:08X}", !crc);
}
