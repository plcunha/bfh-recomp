// 006ee0c1 FUN_006ee0c1 [[006ee0c1, 006ee0ee]]

void __fastcall FUN_006ee0c1(int param_1)

{
  if (*(char *)(param_1 + 0x68) != '\0') {
    *(undefined4 *)(param_1 + 0xac) = 0;
    *(undefined1 *)(param_1 + 0xb0) = 0;
    *(undefined1 *)(param_1 + 0xb1) = 0;
    (**(code **)(*(int *)(param_1 + 4) + 0x1f0))();
    *(undefined1 *)(param_1 + 0x68) = 0;
  }
  return;
}


