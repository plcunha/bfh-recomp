// 0082b3db FUN_0082b3db [[0082b3db, 0082b479]]

int __thiscall FUN_0082b3db(int param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  char cVar2;
  int iVar3;
  
  FUN_0081408c(*(undefined4 *)(param_1 + 0xf8),0x5c1);
  FUN_0081401c(0);
  FUN_0084924a(5);
  FUN_00813f05(&param_2,0x20);
  puVar1 = *(undefined4 **)(param_1 + 0x100);
  if (*(char *)(puVar1 + 8) == '\0') {
    cVar2 = (**(code **)(**(int **)(param_1 + 0xd8) + 8))
                      (*puVar1,((uint)puVar1[6] >> 3) + (uint)((puVar1[6] & 7) != 0));
    iVar3 = (-(uint)(cVar2 != '\0') & 0xfffffffa) + 6;
  }
  else {
    puVar1[9] = 0;
    *(undefined1 *)(puVar1 + 8) = 0;
    iVar3 = 9;
  }
  return iVar3;
}


