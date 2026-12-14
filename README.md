# COMP1028 基础菜单

`menu.c` 是菜单实现。公共类型取自小组的 `dsir_common.h`。目前只有公共头文件，因此包内提供了可独立编译的演示后端 `demo_backend.c` 和对应头文件。两份后端文件负责加载、分词、建立倒排索引和按词频搜索。组内合并时，先用实际接口替换菜单中的演示调用，再按组员的返回值和释放约定检查各分支。演示版的文档 ID 连续且从 1 开始，所以用 `id - 1` 取数组元素。若组内 ID 规则不同，要按 ID 查找文档。

## 运行

1. 将原来的 `bbcsport.zip` 解压到本目录，确认 `documents.txt` 和 `bbcsport/` 在同一级。清单里的路径以程序工作目录为准。
2. 在当前目录编译。

   ```sh
   gcc -std=c11 -Wall -Wextra -pedantic -O2 menu.c demo_backend.c -o dsir.exe
   ```

3. Windows PowerShell 运行 `./dsir.exe`，按 `1` 后直接回车使用默认清单，再按 `2` 建索引。
4. 按 `3` 看统计，按 `4` 搜索，按 `5` 按 ID 看文章及该篇统计，按 `6` 在当前目录写入 `report.txt`，按 `7` 退出。再次保存会刷新报告。

查询示例：`andy roddick` 或 `andy    roddick` 均命中 87 篇，`WIMBLEDON!` 命中 29 篇，`quantumbanana` 命中 0 篇。默认显示前 5 条。报告保存语料统计，以及最近一次有效查询的命中总数和已显示的结果。

调试时将 main 中的 debug 改成 1，重新编译即可查看文档数量、索引和查询状态。
