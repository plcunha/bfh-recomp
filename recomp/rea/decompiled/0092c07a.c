// 0092c07a FUN_0092c07a [[0092c07a, 0092c0c1]]

undefined4 __thiscall FUN_0092c07a(int param_1,char param_2)

{
  int iVar1;
  undefined4 uVar2;
  
  if (*(int *)(param_1 + 0x158) == 0) {
    iVar1 = FUN_0040329c(0x3c);
    if (iVar1 == 0) {
      uVar2 = 0;
    }
    else {
      uVar2 = FUN_00705121();
    }
    *(undefined4 *)(param_1 + 0x158) = uVar2;
    FUN_0092ba7e();
  }
  if (param_2 != '\0') {
    FUN_0092ba7e();
  }
  return *(undefined4 *)(param_1 + 0x158);
}


