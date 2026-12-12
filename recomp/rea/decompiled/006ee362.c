// 006ee362 FUN_006ee362 [[006ee362, 006ee3b9]]

int __fastcall FUN_006ee362(int *param_1)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  
  iVar1 = (**(code **)(*param_1 + 0xc4))();
  if (iVar1 == -1) {
    iVar1 = -1;
  }
  else {
    uVar2 = (**(code **)(*param_1 + 0xcc))();
    if (uVar2 == 0xffffffff) {
      iVar1 = -1;
    }
    else {
      iVar1 = 0;
      uVar4 = 0;
      if (uVar2 != 0) {
        do {
          iVar3 = (**(code **)(*param_1 + 0xc0))(uVar4);
          if (iVar3 == -1) {
            return -1;
          }
          iVar1 = iVar1 + iVar3;
          uVar4 = uVar4 + 1;
        } while (uVar4 < uVar2);
      }
    }
  }
  return iVar1;
}


