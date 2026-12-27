# w510-tsensor

华为擎云 W510（鲲鹏 HIP08）只读 CPU 温度驱动。提供 Linux hwmon 接口、DKMS 构建和 systemd 开机加载。GPL-2.0-only，独立社区项目。

## 适用范围

仅在 HUAWEIPGU-WBY0、主板 HUAWEIPGU-WBY0-PCB、产品版本 D1070、BIOS 1.11、MIDR 0x481fd010 的组合上启用。

**硬件风险**  该驱动读取固定的 MMIO 地址，由固件初始化硬件。不同硬件或固件可能限制访问，引发 ARM SError 或重启。请保留机型检查，首次安装前保存工作。安装会立即启用读取。驱动不写寄存器、不控制风扇、不设置过热保护阈值，不能作为安全保护装置。

## 用 APT 安装（推荐）

从 [GitHub Releases](https://github.com/lilmik/w510-tsensor/releases/latest) 下载 [ARM64 安装包](https://github.com/lilmik/w510-tsensor/releases/download/v0.3.0/w510-tsensor-dkms_0.3.0-1_arm64.deb) 和 [SHA-256 校验文件](https://github.com/lilmik/w510-tsensor/releases/download/v0.3.0/w510-tsensor-dkms_0.3.0-1_arm64.deb.sha256)。在下载目录打开终端。安装包包含驱动源码，APT 会处理 DKMS 3、GCC、make、kmod 等依赖。需要 systemd 和与当前内核匹配的头文件。

```bash
sha256sum -c w510-tsensor-dkms_0.3.0-1_arm64.deb.sha256
test -f "/lib/modules/$(uname -r)/build/Makefile" || sudo apt install "linux-headers-$(uname -r)"
```

**从 v0.2.0 脚本版迁移**　如果已用旧脚本安装，先完成上面的校验并确保头文件可用，再运行以下命令。卸载会暂时停止测温。全新安装、升级已有 DEB 包请跳过这一步。安装包检测到旧脚本时会拒绝覆盖。

```bash
sudo /usr/local/sbin/w510-tsensor uninstall
```

**安装并验证**

```bash
sudo apt install ./w510-tsensor-dkms_0.3.0-1_arm64.deb
w510-tsensor read
sudo w510-tsensor status
```

安装时默认启用服务。如果 Deepin 的不可变系统提示重启后生效，请按系统提示重启再验证。如果启用了强制模块签名，请确保系统信任 DKMS 签名密钥。重开 btop，CPU Sensor 设为 Auto，或选 w510_cpu/Package id 0。

### 用 APT 管理

| 操作 | 命令 |
|---|---|
| 查看安装版本 | `dpkg-query -W w510-tsensor-dkms` |
| 查看软件包文件 | `dpkg -L w510-tsensor-dkms` |
| 开启服务和开机启动 | `sudo systemctl enable --now w510-tsensor.service` |
| 停止并禁用 | `sudo systemctl disable --now w510-tsensor.service` |
| 卸载 | `sudo apt remove w510-tsensor-dkms` |
| 彻底清理 | `sudo apt purge w510-tsensor-dkms` |

升级驱动时，下载并校验新版 DEB，再运行 `sudo apt install ./新版文件名.deb`，无需先卸载旧 DEB。软件包升级保留手动禁用的服务状态。GitHub Releases 分发本地包，未添加 APT 软件源。内核升级后的 DKMS 自动编译与驱动新版本下载是两项独立操作。

### 从源码安装（可选）

与 DEB 二选一。源码方式需自行安装 DKMS 3 和构建依赖。

```bash
git clone https://github.com/lilmik/w510-tsensor.git
cd w510-tsensor
./w510-tsensor check
sudo ./w510-tsensor install
```

脚本版使用 `/usr/local/sbin/w510-tsensor`，卸载命令为 `sudo /usr/local/sbin/w510-tsensor uninstall`。DEB 版使用 `/usr/bin/w510-tsensor`，请通过 APT 卸载。

服务采用 Type=oneshot，成功后显示 active (exited)。hwmon 名称为 w510_cpu，temp1_label 为 Package id 0，temp1_input 单位为毫摄氏度。48000 表示 48°C。hwmon 编号可能随启动顺序变化。

## 内核更新

- Deepin 只读系统使用 /var/lib/w510-tsensor 下的独立 DKMS 目录。每次启动按 uname -r 查找模块，缺失时自动编译并缓存，再核对名称、版本和 vermagic。模块从缓存直接加载，专用 status 命令中显示 built。普通 dkms status 不列出这棵独立目录。
- 可写系统使用 /usr/src 和系统 DKMS，AUTOINSTALL=yes。内核包的 DKMS 钩子负责安装新模块。启动时若缺少当前内核模块，服务会补做 dkms install。
- 模块默认关闭物理访问，服务显式传入 allow_mmio=1。不会修改 GRUB、重新挂载 /usr 或捆绑固件。

新内核缺少头文件时，安装匹配的 linux-headers 后运行 sudo systemctl restart w510-tsensor。若 DEB 配置阶段因缺少构建依赖而失败，补齐依赖后执行 `sudo dpkg --configure w510-tsensor-dkms`。

## 故障恢复

```bash
journalctl -b -u w510-tsensor.service --no-pager
systemctl status w510-tsensor.service
```

若系统启动异常，可在 GRUB 临时加内核参数 w510_tsensor.disable=1 跳过服务。若加载途中断电或崩溃，/var/lib/w510-tsensor/load-pending 会阻止下一次自动访问。先排查原因，确认可安全重试后再移除此标记并重启服务。

## v0.3.0 实机验证

在 Deepin 25 ARM64（内核 `6.18.48-arm64-desktop-rolling`）上，已从 v0.2.0 脚本版迁移到 `w510-tsensor-dkms 0.3.0-1`。重启后，systemd 在开机约 6.9 秒时自动加载了独立 DKMS 缓存中的 v0.3.0 模块。btop 使用 Auto 连续三次显示 47°C，与同期 hwmon 的 46–48°C 一致。

迁移后进行的 8 线程短时测试中，温度从 47°C 升至 49°C，停止负载后回到 47°C。这组读数用于检查传感器响应，不能作为其他机器的温度标准。

本次重启沿用了同一内核。6.18.36 和 6.6.159 通过了隔离 DKMS 构建，实际升级内核后的自动重编译尚未验证。

## 原理与测试

两路片内传感器分别检查有效位并读取 10 位采样码，根据各自的校准字进行双点、单点或默认换算。取较高值作为 CPU 封装温度，分辨率 1°C。没有逐核心读数。任一路无效时返回错误。公式来自对 W510 1.11 测温逻辑的离线分析，曾用 11,500 组正温模拟数据对照验证。未使用外部仪器校准。

在源码目录以普通用户运行。第一条测试转换和服务语法，第二条在临时目录内执行 DKMS 构建与缓存检查，可追加本机已安装头文件的其他内核版本。

```bash
bash tests/check.sh
bash tests/dkms.sh "$(uname -r)"
```

本仓库只发布源码、服务、测试与说明，不包含 BIOS、设备转储或预编译内核模块。


## 维护 DEB 包

在仓库根目录运行 `./packaging/build-deb.sh`，生成 `dist/` 下的 ARM64 DEB 及 SHA-256 文件。只修改打包逻辑时可用 `./packaging/build-deb.sh 2` 递增 Debian 修订号。构建使用 dpkg-deb，无需 root。

在匹配的 W510 上以普通用户运行 `bash tests/deb.sh`。需安装 bubblewrap、DKMS 和对应的内核头文件，并允许用户命名空间。测试隔离了 dpkg 数据库和系统目录，覆盖旧版冲突、两种 DKMS 模式、升级保留禁用状态、移除与清理。测试不会启动宿主服务或加载内核模块。
