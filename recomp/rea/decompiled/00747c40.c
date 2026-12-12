// 00747c40 FUN_00747c40 [[00747c40, 00747c64]]

void __fastcall FUN_00747c40(int *param_1)

{
  FUN_0065a12a();
  if (param_1[0xd] != 0) {
    *(undefined1 *)((int)param_1 + 0x20d) = 1;
    (**(code **)(*param_1 + 0x54))(0,0x800);
  }
  return;
}


