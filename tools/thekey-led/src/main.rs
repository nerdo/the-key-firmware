// The Key's host LED channel: hidapi adapter and exit codes.

use std::ffi::CString;
use std::process::ExitCode;

use clap::Parser;
use hidapi::{HidApi, HidDevice};
use thekey_led::{Candidate, Cli, PRODUCT_ID, REPORT_LEN, VENDOR_ID, Writer, command_report, format_report, frame_report, select_path, send};

struct DeviceWriter {
    device: HidDevice,
    with_report_id: bool,
}

impl Writer for DeviceWriter {
    fn write_report(&self, report: &[u8]) -> Result<usize, String> {
        let framed = frame_report(report, self.with_report_id);
        self.device.write(&framed).map_err(|error| error.to_string())
    }
}

impl DeviceWriter {
    fn read_echo(&self, buffer: &mut [u8], timeout_ms: i32) -> Result<usize, String> {
        self.device
            .read_timeout(buffer, timeout_ms)
            .map_err(|error| format!("cannot read the echo: {error}"))
    }
}

struct Failure {
    code: u8,
    message: String,
}

impl Failure {
    fn invalid(message: String) -> Self {
        Self { code: 2, message }
    }

    fn device(message: String) -> Self {
        Self { code: 1, message }
    }
}

fn run(cli: &Cli) -> Result<(), Failure> {
    let report = command_report(cli).map_err(Failure::invalid)?;

    let mut api = HidApi::new().map_err(|error| Failure::device(format!("cannot start hidapi: {error}")))?;

    // macOS opens HID devices exclusively by default. Seizing the interface on
    // every invocation races the system's own access, so open it shared.
    #[cfg(target_os = "macos")]
    api.set_open_exclusive(false);
    api.add_devices(VENDOR_ID, PRODUCT_ID)
        .map_err(|error| Failure::device(format!("cannot list HID devices: {error}")))?;

    let candidates: Vec<Candidate> = api
        .device_list()
        .map(|device| Candidate {
            path: device.path().to_bytes().to_vec(),
            usage_page: device.usage_page(),
            usage: device.usage(),
        })
        .collect();

    let path = select_path(&candidates, cli.path.as_deref().map(str::as_bytes))
        .ok_or_else(|| Failure::device("The Key's raw HID interface was not found".to_string()))?;

    let path = CString::new(path).map_err(|_| Failure::device("the device path holds a zero byte".to_string()))?;
    let device = api
        .open_path(&path)
        .map_err(|error| Failure::device(format!("cannot open The Key's raw HID interface: {error}")))?;

    // macOS and Windows pass byte 0 as the HID report ID, so the report gets a
    // leading zero there. Linux hidraw sends the buffer as the report itself.
    let with_report_id = cfg!(any(target_os = "macos", target_os = "windows"));
    let writer = DeviceWriter { device, with_report_id };
    send(&writer, &report).map_err(Failure::device)?;

    if cli.echo {
        let mut buffer = [0u8; REPORT_LEN];
        match writer.read_echo(&mut buffer, 500) {
            Ok(length) => println!("{}", format_report(&buffer[..length])),
            Err(message) => return Err(Failure::device(message)),
        }
    }

    Ok(())
}

fn main() -> ExitCode {
    let cli = Cli::parse();
    match run(&cli) {
        Ok(()) => ExitCode::SUCCESS,
        Err(failure) => {
            eprintln!("{}", failure.message);
            ExitCode::from(failure.code)
        }
    }
}
