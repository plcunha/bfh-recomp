// 00929733 FUN_00929733 [[00929733, 00929747]]

void __thiscall FUN_00929733(int param_1,uint param_2,uint param_3)

{
  *(uint *)(param_1 + 0x48) = (*(uint *)(param_1 + 0x48) | param_2) & ~param_3;
  return;
}


