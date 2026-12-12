// 006eeb9b FUN_006eeb9b [[006eeb9b, 006eebec]]

void __thiscall FUN_006eeb9b(int param_1)

{
  int iVar1;
  int iVar2;
  undefined4 *puVar3;
  undefined4 in_stack_0000011c;
  undefined4 auStack_134 [70];
  undefined4 uStack_1c;
  uint uStack_18;
  
  if (*(int **)(param_1 + 0x30) != (int *)0x0) {
    iVar1 = **(int **)(param_1 + 0x30);
    uStack_18 = 0x6eebbb;
    iVar2 = FUN_006edc7a();
    uStack_18 = (uint)(iVar2 != 0);
    uStack_1c = in_stack_0000011c;
    puVar3 = auStack_134;
    for (iVar2 = 0x46; register0x00000010 = (BADSPACEBASE *)((int)register0x00000010 + 4),
        iVar2 != 0; iVar2 = iVar2 + -1) {
      *puVar3 = *(undefined4 *)register0x00000010;
      puVar3 = puVar3 + 1;
    }
    (**(code **)(iVar1 + 0x8c))();
  }
  return;
}


