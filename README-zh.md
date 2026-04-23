# mesonfmt

`mesonfmt` 用于解析与格式化 Meson 构建脚本，并提供 AST dump / lint / merge 工具。  
解析器基于 Flex/Bison，实现同时输出 shared/static 库供其他程序复用。

## 仓库结构

- `src/` - parser、AST、formatter/linter 与 CLI 工具
- `tests/` - parser/format/lint 测试
- `example/` - 真实 Meson 脚本回归样例
- `debian/` - Debian 打包元数据
- `meson.build` - 顶层构建定义

## 命令行工具

### `mesondump`

```bash
mesondump [OPTION]... <meson.build> [more files...]
```

解析输入并按缩进打印 AST。

### `mesonfmt`

```bash
mesonfmt [OPTION]... <meson.build> [more files...]
```

默认会直接回写输入文件（规范缩进与空白的 pretty 结果）。  
使用 `-p` / `--preserve` 切换为保留模式：依据 AST+源码位置信息重建布局；
注释会被保留并优先回填，不足部分再做空格插补。

### `mesonpretty`

```bash
mesonpretty [OPTION]... <meson.build> [more files...]
```

进行 pretty 格式化（缩进和空白重排），保持语句顺序。
默认会直接回写输入文件。

### `mesonlint`

```bash
mesonlint [OPTION]... <meson.build> [more files...]
```

基于 AST 输出静态检查告警/错误。

### `mesonunion`

```bash
mesonunion [OPTION]... <meson.build> <meson.build> [...]
```

用于合并多个 Meson 脚本，适合 Meson 项目整合场景。  
合并策略保持语句顺序、保留第一个 `project()`、去重完全相同语句，并自动处理变量重名（重命名）。

### 通用选项

所有工具都支持：

- `-v`, `--verbose`
- `-q`, `--quiet`
- `-h`, `--help`
- `--version`

另外：

- `mesonfmt`, `mesonpretty`：`-C`, `--color`
- `mesonfmt`, `mesonpretty`：`-c`, `--stdout`
- `mesonfmt`, `mesonpretty`：`-o`, `--output FILE`（多输入时拼接）
- `mesonfmt`：`-p`, `--preserve`
- `mesonunion`：`-p`, `--preserve`

### 颜色输出

`mesonfmt` 与 `mesonpretty` 支持 `--color`，输出 ANSI CSI 转义高亮。

## Bash 补全与 man 手册

安装后会包含：

- `mesondump` / `mesonfmt` / `mesonpretty` / `mesonlint` / `mesonunion` 的 Bash completion
- 上述全部工具的 `man1` 手册页

安装后可验证：

```bash
man mesonfmt
man mesondump
```

## 构建与测试

### 构建依赖

```bash
sudo apt install meson ninja-build g++ flex bison pkg-config
```

### 配置并构建

使用绝对构建目录 `/build`：

```bash
meson setup /build /home/cursor/mesonfmt
meson compile -C /build
```

### 运行测试

```bash
meson test -C /build
```

## 安装

```bash
meson install -C /build
```

## Debian 打包

```bash
dpkg-buildpackage -us -uc
```

## 许可证

Copyright (C) 2026 Lenik <mesonfmt@bodz.net>

采用 **AGPL-3.0-or-later** 许可。  
本项目明确反对 AI 剥削与 AI 霸权，反对无脑 MIT 式许可证和政治愚蠢的 BSD 式许可证。  
完整文本及项目补充条款见 `LICENSE`。
