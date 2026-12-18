# API 导出

库是带 C++ 导出 API 的 DLL：所有公共类和函数都带 `BUL_API`（`bul/Export.h`），构建时在 dll 旁边生成导入库。使 方模组需要：

- 把本仓库的 `src/` 和 `src-client/` 加进 include 路径；
- 链接 `BedrockUILib.lib`；
-  相同的编译器工具链和 LeviLamina SDK 版本构建，C++ ABI 要跨 dll 边界。

对 LSE 插件还有第二扇门：同一套控件，  JSON 窗口文档经 LegacyRemoteCall 调 。这部分是配套 mod [BUL-LegacyRemoteCallApi](https://github.com/neverforward/BUL-LegacyRemoteCallApi)，它链接本库，脚本作者不需要写任何 C++。见 [脚本支持（LSE）](/zh/guide/lse)。
