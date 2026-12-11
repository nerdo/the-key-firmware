// The Key's host LED channel: the report, the interface choice, and the write.

use clap::{Parser, Subcommand};

pub const REPORT_LEN: usize = 32;
pub const OP_SET: u8 = 1;
pub const OP_CLEAR: u8 = 2;
pub const KEY_COUNT: u8 = 3;
pub const ALL_KEYS: u8 = (1 << KEY_COUNT) - 1;

pub const VENDOR_ID: u16 = 0x359B;
pub const PRODUCT_ID: u16 = 0x000E;
pub const RAW_USAGE_PAGE: u16 = 0xFF60;
pub const RAW_USAGE: u16 = 0x61;

#[derive(Parser, Debug)]
#[command(name = "thekey-led", about = "Holds The Key's lights from the computer")]
pub struct Cli {
    /// Raw HID path, when more than one The Key is connected
    #[arg(long, value_name = "PATH")]
    pub path: Option<String>,
    /// Print the report the firmware echoes back, to prove it arrived
    #[arg(long)]
    pub echo: bool,
    #[command(subcommand)]
    pub command: Command,
}

#[derive(Subcommand, Debug)]
pub enum Command {
    /// Hold keys until the CLI releases them
    Hold {
        /// 1, 2 or 3
        keys: Vec<String>,
        /// Only the CLI can release the keys
        #[arg(long)]
        lock: bool,
    },
    /// Release keys
    Release {
        /// 1, 2, 3 or all
        keys: Vec<String>,
    },
}

#[derive(Debug, Clone, PartialEq)]
pub struct Candidate {
    pub path: Vec<u8>,
    pub vendor_id: u16,
    pub product_id: u16,
    pub usage_page: u16,
    pub usage: u16,
}

pub trait Writer {
    fn write_report(&self, report: &[u8]) -> Result<usize, String>;
}

// A writer that can also read the firmware's echo.
pub trait Link: Writer {
    fn read_report(&self, buffer: &mut [u8], timeout_ms: i32) -> Result<usize, String>;
}

pub fn build_report(opcode: u8, mask: u8, lock_mask: u8) -> [u8; REPORT_LEN] {
    let mut report = [0u8; REPORT_LEN];
    report[0] = opcode;
    report[1] = mask;
    report[2] = lock_mask;
    report
}

pub fn parse_keys(values: &[String]) -> Result<u8, String> {
    let mut mask = 0;
    for value in values {
        let key: u8 = value
            .parse()
            .map_err(|_| format!("key {value} is not 1, 2 or 3"))?;
        if !(1..=KEY_COUNT).contains(&key) {
            return Err(format!("key {value} is not 1, 2 or 3"));
        }
        mask |= 1 << (key - 1);
    }
    Ok(mask)
}

// Other QMK keyboards use the same raw HID usage page, so the IDs pick The Key.
pub fn is_the_key(candidate: &Candidate) -> bool {
    candidate.vendor_id == VENDOR_ID && candidate.product_id == PRODUCT_ID
}

pub fn is_raw_hid(candidate: &Candidate) -> bool {
    candidate.usage_page == RAW_USAGE_PAGE && candidate.usage == RAW_USAGE
}

pub fn select_path(candidates: &[Candidate], path: Option<&[u8]>) -> Option<Vec<u8>> {
    candidates
        .iter()
        .find(|candidate| is_the_key(candidate) && is_raw_hid(candidate) && path.is_none_or(|path| candidate.path == path))
        .map(|candidate| candidate.path.clone())
}

pub fn command_report(cli: &Cli) -> Result<[u8; REPORT_LEN], String> {
    match &cli.command {
        Command::Hold { keys, lock } => {
            let mask = parse_keys(keys)?;
            Ok(build_report(OP_SET, mask, if *lock { mask } else { 0 }))
        }
        Command::Release { keys } => {
            let mask = if keys.len() == 1 && keys[0] == "all" {
                ALL_KEYS
            } else {
                parse_keys(keys)?
            };
            Ok(build_report(OP_CLEAR, mask, 0))
        }
    }
}

pub fn frame_report(report: &[u8], with_report_id: bool) -> Vec<u8> {
    if !with_report_id {
        return report.to_vec();
    }
    let mut framed = Vec::with_capacity(report.len() + 1);
    framed.push(0);
    framed.extend_from_slice(report);
    framed
}

pub fn format_report(report: &[u8]) -> String {
    report.iter().map(|byte| format!("{byte:02X}")).collect::<Vec<_>>().join(" ")
}

// The firmware echoes each report. A missing or different echo means the
// report did not arrive as sent, so it is an error rather than a retry.
pub fn send_checked(link: &dyn Link, report: &[u8]) -> Result<Vec<u8>, String> {
    link.write_report(report)?;
    let mut echo = [0u8; REPORT_LEN];
    let length = link.read_report(&mut echo, 500)?;
    if echo[..length] == *report {
        return Ok(echo[..length].to_vec());
    }
    Err(format!(
        "The Key echoed a different report\n  sent:   {}\n  echoed: {}",
        format_report(report),
        format_report(&echo[..length])
    ))
}

pub fn send(writer: &dyn Writer, report: &[u8]) -> Result<(), String> {
    writer
        .write_report(report)
        .map(|_| ())
        .map_err(|error| format!("cannot write to The Key: {error}"))
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::cell::RefCell;

    #[derive(Default)]
    struct FakeWriter {
        written: RefCell<Vec<Vec<u8>>>,
    }

    impl Writer for FakeWriter {
        fn write_report(&self, report: &[u8]) -> Result<usize, String> {
            self.written.borrow_mut().push(report.to_vec());
            Ok(report.len())
        }
    }

    // Spec: tests/test_thekey_led.py:L15-L20@jj:c3c06b54
    // "A hold report carries opcode 1, the keys and the locks, in 32 bytes."
    #[test]
    fn a_hold_report_carries_the_opcode_the_keys_and_the_locks() {
        let report = build_report(OP_SET, 0x01, 0x01);
        assert_eq!(report.len(), 32);
        assert_eq!(&report[..4], &[1, 1, 1, 0]);
    }

    // Spec: tests/test_thekey_led.py:L22-L25@jj:c3c06b54
    // "Keys 1 and 2 become the first two bits."
    #[test]
    fn keys_1_and_2_become_the_first_two_bits() {
        assert_eq!(parse_keys(&["1".to_string(), "2".to_string()]), Ok(0x03));
    }

    // Spec: tests/test_thekey_led.py:L83-L89@jj:c3c06b54
    // "Key 4 is rejected, and the message names it."
    #[test]
    fn key_4_is_rejected_with_its_name() {
        assert_eq!(
            parse_keys(&["4".to_string()]),
            Err("key 4 is not 1, 2 or 3".to_string())
        );
    }

    // Spec: tests/test_thekey_led.py:L42-L53@jj:c3c06b54
    // "The raw HID interface is chosen, not the keyboard interface."
    #[test]
    fn the_raw_hid_interface_is_chosen() {
        let candidates = vec![
            Candidate { path: b"/dev/hidraw0".to_vec(), vendor_id: VENDOR_ID, product_id: PRODUCT_ID, usage_page: 1, usage: 6 },
            Candidate { path: b"/dev/hidraw1".to_vec(), vendor_id: VENDOR_ID, product_id: PRODUCT_ID, usage_page: RAW_USAGE_PAGE, usage: RAW_USAGE },
        ];
        assert_eq!(select_path(&candidates, None), Some(b"/dev/hidraw1".to_vec()));
    }

    // Spec: the Mac lists a dCorne mini with the same raw HID usage page as The
    // Key (ioreg output, 2026-12-11), and the CLI reached it, which answered
    // with VIA's protocol version reply `01 00 09`.
    // "Another QMK keyboard listed first is skipped; The Key's raw HID interface is chosen."
    #[test]
    fn another_qmk_keyboard_listed_first_is_skipped() {
        let candidates = vec![
            Candidate {
                path: b"/dev/hidraw4".to_vec(),
                vendor_id: 0x4653,
                product_id: 0x0001,
                usage_page: RAW_USAGE_PAGE,
                usage: RAW_USAGE,
            },
            Candidate {
                path: b"/dev/hidraw1".to_vec(),
                vendor_id: VENDOR_ID,
                product_id: PRODUCT_ID,
                usage_page: RAW_USAGE_PAGE,
                usage: RAW_USAGE,
            },
        ];
        assert_eq!(select_path(&candidates, None), Some(b"/dev/hidraw1".to_vec()));
    }

    // Spec: the CLI's --path option, requested 2026-12-10
    // "A given path is used only when it is the raw HID interface."
    #[test]
    fn a_given_path_is_used_only_when_it_is_the_raw_hid_interface() {
        let candidates = vec![
            Candidate { path: b"/dev/hidraw0".to_vec(), vendor_id: VENDOR_ID, product_id: PRODUCT_ID, usage_page: 1, usage: 6 },
            Candidate { path: b"/dev/hidraw1".to_vec(), vendor_id: VENDOR_ID, product_id: PRODUCT_ID, usage_page: RAW_USAGE_PAGE, usage: RAW_USAGE },
        ];
        assert_eq!(
            select_path(&candidates, Some(b"/dev/hidraw1")),
            Some(b"/dev/hidraw1".to_vec())
        );
        assert_eq!(select_path(&candidates, Some(b"/dev/hidraw0")), None);
    }

    // Spec: tests/test_thekey_led.py:L27-L40@jj:c3c06b54
    // "hold 1 --lock builds a locked hold report."
    #[test]
    fn hold_1_with_lock_builds_a_locked_hold_report() {
        let cli = Cli::parse_from(["thekey-led", "hold", "1", "--lock"]);
        assert_eq!(&command_report(&cli).unwrap()[..3], &[1, 1, 1]);
    }

    // Spec: tests/test_thekey_led.py:L35-L40@jj:c3c06b54
    // "release 1 builds a clear report."
    #[test]
    fn release_1_builds_a_clear_report() {
        let cli = Cli::parse_from(["thekey-led", "release", "1"]);
        assert_eq!(&command_report(&cli).unwrap()[..3], &[2, 1, 0]);
    }

    // Spec: README.md:L25-L31@jj:758cac88 (the command table)
    // "release all clears all three keys."
    #[test]
    fn release_all_builds_a_clear_all_report() {
        let cli = Cli::parse_from(["thekey-led", "release", "all"]);
        assert_eq!(&command_report(&cli).unwrap()[..3], &[2, 7, 0]);
    }

    #[derive(Default)]
    struct FakeLink {
        echoes: std::cell::RefCell<Vec<Vec<u8>>>,
        writes: std::cell::Cell<usize>,
    }

    impl Writer for FakeLink {
        fn write_report(&self, _report: &[u8]) -> Result<usize, String> {
            self.writes.set(self.writes.get() + 1);
            Ok(REPORT_LEN)
        }
    }

    impl Link for FakeLink {
        fn read_report(&self, buffer: &mut [u8], _timeout_ms: i32) -> Result<usize, String> {
            let echo = self.echoes.borrow_mut().remove(0);
            let length = echo.len();
            buffer[..length].copy_from_slice(&echo);
            Ok(length)
        }
    }

    // A wrong echo first, then the right one: a retry would hide the wrong one.
    fn wrong_then_right(report: &[u8]) -> FakeLink {
        let mut wrong = vec![1u8, 0, 9];
        wrong.resize(REPORT_LEN, 0);
        FakeLink {
            echoes: std::cell::RefCell::new(vec![wrong, report.to_vec()]),
            writes: std::cell::Cell::new(0),
        }
    }

    // Spec: a lost report must not exit 0 (user report 2026-12-10: release 3
    // exited 0 and the light stayed on); the retry was removed 2026-12-11.
    // "A mismatched echo is an error that shows the sent and the echoed report."
    #[test]
    fn a_mismatched_echo_is_an_error_showing_both_reports() {
        let report = build_report(OP_SET, 0x01, 0x00);
        let fake = wrong_then_right(&report);
        let mut wrong = vec![1u8, 0, 9];
        wrong.resize(REPORT_LEN, 0);

        assert_eq!(
            send_checked(&fake, &report),
            Err(format!(
                "The Key echoed a different report\n  sent:   {}\n  echoed: {}",
                format_report(&report),
                format_report(&wrong)
            ))
        );
    }

    // Spec: the retry was removed 2026-12-11, so a fault shows on the first try.
    // "A report is written once, even when its echo does not match."
    #[test]
    fn a_report_is_written_once_when_its_echo_does_not_match() {
        let report = build_report(OP_SET, 0x01, 0x00);
        let fake = wrong_then_right(&report);

        let _ = send_checked(&fake, &report);

        assert_eq!(fake.writes.get(), 1);
    }

    // Spec: the firmware echoes each report (thekey.c raw_hid_receive).
    // "A matching echo is returned."
    #[test]
    fn a_matching_echo_is_returned() {
        let report = build_report(OP_SET, 0x01, 0x00);
        let fake = FakeLink {
            echoes: std::cell::RefCell::new(vec![report.to_vec()]),
            writes: std::cell::Cell::new(0),
        };

        assert_eq!(send_checked(&fake, &report), Ok(report.to_vec()));
    }

    // Spec: hidapi's macOS set_report treats byte 0 as the report ID
    // (mac/hid.c, read 2026-12-10). A report ID of 0 carries the payload.
    // "A framed report puts the zero report ID in front."
    #[test]
    fn a_framed_report_puts_the_zero_report_id_in_front() {
        let report = build_report(OP_CLEAR, 0x04, 0);
        let framed = frame_report(&report, true);
        assert_eq!(framed.len(), 33);
        assert_eq!(framed[0], 0);
        assert_eq!(&framed[1..], &report[..]);
    }

    // Spec: hidapi's Linux hidraw write sends the buffer as the report
    // (linux/hid.c, read 2026-12-10), so the report carries no report ID byte.
    // "An unframed report is the report itself."
    #[test]
    fn an_unframed_report_is_the_report_itself() {
        let report = build_report(OP_CLEAR, 0x04, 0);
        assert_eq!(frame_report(&report, false), report.to_vec());
    }

    // Spec: the firmware echoes each report (thekey.c raw_hid_receive)
    // "A report prints as two uppercase hex digits per byte, space separated."
    #[test]
    fn a_report_prints_as_hex_bytes() {
        assert_eq!(format_report(&[2, 4, 0]), "02 04 00");
    }

    // Spec: tests/test_thekey_led.py:L55-L81@jj:c3c06b54
    // "The report is written to the writer."
    #[test]
    fn the_report_is_written_to_the_writer() {
        let fake = FakeWriter::default();
        let report = build_report(OP_SET, 0x01, 0x00);
        send(&fake, &report).unwrap();
        assert_eq!(fake.written.borrow().as_slice(), &[report.to_vec()]);
    }
}
