// 006a6196 FUN_006a6196 [[006a6196, 006a61e8]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006a6196(int param_1)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar1 = (**(code **)(*(int *)(param_1 + -8) + 0x10))();
  iVar2 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
  if (iVar1 == iVar2) {
    (**(code **)(*_DAT_011e2548 + 0x88))();
    iVar1 = *_DAT_011df164;
    uVar3 = (**(code **)(*_DAT_011e2548 + 0x80))(0);
    (**(code **)(iVar1 + 0x14))(0,0xd,uVar3);
  }
  return;
}


