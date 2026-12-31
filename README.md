# Crow Server Setup

Crow Server Setup is a local dashboard for configuring and managing services on an Ubuntu Server NAS. The C backend serves the Preact interface and API from the same local origin.

## Download

- [Download the source ZIP](https://github.com/thegesse/NAS-setup-dashboard/archive/refs/heads/master.zip)
- [Open the GitHub repository](https://github.com/thegesse/NAS-setup-dashboard)

These links provide source code after the `master` branch is pushed to GitHub. There is no prebuilt installer or release binary yet.

## Quick start

After downloading the source and installing the prerequisites for your system, you can run the included installer directly from the project root:

- Linux: make the script executable once, then run it:

  ```sh
  chmod +x ./install-linux.sh
  ./install-linux.sh
  ```

- Windows PowerShell: there is no `chmod` step. Run the script with a process-scoped execution-policy bypass:

  ```powershell
  powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\install-windows.ps1
  ```

The Linux script installs UI dependencies, configures `crow-server-setup.local`, builds the dashboard, and starts it. The Windows script checks its prerequisites, configures the hostname, installs UI dependencies, and attempts the native build and launch; that path still needs verification. Open <http://crow-server-setup.local> on the same computer after the server starts.

## Requirements

### Linux

- 64-bit Linux
- GCC, Make, and `pkg-config`
- Development libraries for libmicrohttpd, cJSON, and libcurl
- Node.js 22.12 or newer and npm
- Git, if cloning the repository
- OpenSSH client, needed for NAS connection checks and remote setup
- `setcap` (`libcap` on Fedora or `libcap2-bin` on Ubuntu) to let the app bind to port 80 without running it as root

Fedora:

```sh
sudo dnf install git gcc make pkgconf-pkg-config libmicrohttpd-devel cjson-devel libcurl-devel libcap openssh-clients
```

Ubuntu or Debian:

```sh
sudo apt update
sudo apt install git build-essential pkg-config libmicrohttpd-dev libcjson-dev libcurl4-openssl-dev libcap2-bin openssh-client
```

Install Node.js 22.12 or newer from [nodejs.org](https://nodejs.org/en/download/). Vite requires Node.js 20.19+ or 22.12+; this project uses the Vite version in its lockfile.

### Windows

- 64-bit Windows 10 version 1809 or newer
- [MSYS2](https://www.msys2.org/) with its UCRT64 environment for GCC, Make, `pkg-config`, and the C libraries
- Node.js 22.12 or newer with npm, from [nodejs.org](https://nodejs.org/en/download/)
- Git, if cloning the repository
- Windows OpenSSH Client, needed for NAS connections

In an MSYS2 UCRT64 terminal, install the native build packages with:

```sh
pacman -Syu
pacman -S --needed make mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-libmicrohttpd mingw-w64-ucrt-x86_64-cjson mingw-w64-ucrt-x86_64-curl
```

The backend now has Windows-specific process and shutdown code, and a Windows installer is included below. Native Windows compilation and launch have not yet been verified; the installer checks for the required MSYS2 libraries before attempting the build.

## Get the source

Clone the repository:

```sh
git clone https://github.com/thegesse/NAS-setup-dashboard.git
cd NAS-setup-dashboard
```

Or use the source ZIP link above and extract it. Run the following commands from the extracted project root.

## Install and run on Linux

Install the system prerequisites above first, then run the installer as your normal user from the project root:

```sh
./install-linux.sh
```

The installer installs the frontend packages, maps the local hostname, builds the C backend, grants it permission to bind port 80, and starts the dashboard. It asks for `sudo` when it needs to update the hosts file or set the port capability.

Open **http://crow-server-setup.local** in a browser on the same computer. Press `Ctrl+C` in the terminal to stop the server. If you rebuild `main`, repeat the `setcap` command. Port 80 must be available.

## Install and run on Windows

Install the Windows prerequisites above. Open a normal PowerShell window in the project root and run:

```powershell
./install-windows.ps1
```

The installer requests elevation only to update the hosts file, checks whether port 80 already has a listener, installs the frontend packages, builds the C backend, and starts it. It explicitly selects the `main.exe` Makefile target. Native Windows compilation and launch still need verification; if the build fails, use the Linux instructions until the Windows toolchain path is confirmed.

## Frontend development on Linux

Install dependencies with `npm ci` in `Ui/server-guide-ui`. Build the backend from the project root with `make`, apply the Linux `setcap` command, and start it in one terminal with `./main`. In another terminal, run `npm run dev` from `Ui/server-guide-ui`. Vite serves the development UI at <http://localhost:5173> and proxies API requests to the C backend on port 80. For the built dashboard at the hostname above, use `make run` instead.

## Local profile

On first launch, the backend creates `Ressources/user/profile.json` from `Ressources/user/profile.example.json`. The runtime profile is ignored by Git and stores the server address and installed-service state for this computer.
