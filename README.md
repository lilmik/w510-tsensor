# w510-tsensor

华为擎云 W510（鲲鹏 HIP08）只读 CPU 温度驱动。提供 Linux hwmon 接口、DKMS 构建和 systemd 开机加载。GPL-2.0-only，独立社区项目。

## 适用范围

仅在 HUAWEIPGU-WBY0、主板 HUAWEIPGU-WBY0-PCB、产品版本 D1070、BIOS 1.11、MIDR 0x481fd010 的组合上启用。已在 Deepin 25 ARM64 的 6.18.48-arm64-desktop-rolling 上验证。6.18.36 和 6.6.159 通过隔离 DKMS 构建。其他内核和发行版需要另行验证。

**硬件风险**  该驱动读取固定的 MMIO 地址，由固件初始化硬件。不同硬件或固件可能限制访问，引发 ARM SError 或重启。请保留机型检查，首次安装前保存工作。安装会立即启用读取。驱动不写寄存器、不控制风扇、不设置过热保护阈值，不能作为安全保护装置。

## 安装

需要 systemd、DKMS 3、kmod、util-linux、GCC、make 和当前内核的开发头文件。安装新内核时也应安装匹配的头文件。若 Secure Boot 强制模块签名，需使用系统认可的签名密钥。

```bash
git clone https://github.com/lilmik/w510-tsensor.git
cd w510-tsensor
./w510-tsensor check
sudo ./w510-tsensor install
```

check 只检查机型、工具和头文件。安装会编译、加载、验证温度，然后启用开机启动。可识别并替换早期的特定 0.1.0 测试模块。遇到未知的同名模块时先确认其来源。已经运行的 btop 需要重新打开，CPU Sensor 设为 Auto 或选择 w510_cpu/Package id 0。

```bash
/usr/local/sbin/w510-tsensor read
sudo /usr/local/sbin/w510-tsensor status
systemctl is-enabled w510-tsensor.service
systemctl is-active w510-tsensor.service
```

服务采用 Type=oneshot，成功后显示 active (exited)。hwmon 名称为 w510_cpu，temp1_label 为 Package id 0，temp1_input 单位为毫摄氏度。48000 表示 48°C。hwmon 编号可能随启动顺序变化。

## 内核更新

- Deepin 只读系统使用 /var/lib/w510-tsensor 下的独立 DKMS 目录。每次启动按 uname -r 查找模块，缺失时自动编译并缓存，再核对名称、版本和 vermagic。模块从缓存直接加载，专用 status 命令中显示 built。普通 dkms status 不列出这棵独立目录。
- 可写系统使用 /usr/src 和系统 DKMS，AUTOINSTALL=yes。内核包的 DKMS 钩子负责安装新模块。启动时若缺少当前内核模块，服务会补做 dkms install。
- 模块默认关闭物理访问，服务显式传入 allow_mmio=1。不会修改 GRUB、重新挂载 /usr 或捆绑固件。

新内核缺少头文件时，安装匹配的 linux-headers 后运行 sudo systemctl restart w510-tsensor。若安装阶段失败，在排除原因后重新运行安装命令。更新驱动版本时先卸载旧版，再安装新版。

## 故障恢复与卸载

```bash
journalctl -b -u w510-tsensor.service --no-pager
sudo systemctl disable --now w510-tsensor.service
sudo /usr/local/sbin/w510-tsensor uninstall
```

第二条仅禁用开机加载并停止驱动，第三条移除服务、管理脚本和驱动专用文件。若系统启动异常，可在 GRUB 临时加内核参数 w510_tsensor.disable=1 跳过服务。若加载途中断电或崩溃，/var/lib/w510-tsensor/load-pending 会阻止下一次自动访问。先排查原因，确认可安全重试后再移除此标记并重启服务。

## 原理与测试

两路片内传感器分别检查有效位并读取 10 位采样码，根据各自的校准字进行双点、单点或默认换算。取较高值作为 CPU 封装温度，分辨率 1°C。没有逐核心读数。任一路无效时返回错误。公式来自对 W510 1.11 测温逻辑的离线分析，曾用 11,500 组正温模拟数据对照验证。未使用外部仪器校准。

在源码目录以普通用户运行。第一条测试转换和服务语法，第二条在临时目录内执行 DKMS 构建与缓存检查，可追加本机已安装头文件的其他内核版本。

```bash
bash tests/check.sh
bash tests/dkms.sh "$(uname -r)"
```

本仓库只发布源码、服务、测试与说明，不包含 BIOS、设备转储或预编译内核模块。
