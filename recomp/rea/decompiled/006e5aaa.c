// 006e5aaa FUN_006e5aaa [[006e5aaa, 006e5ac3]]

void __fastcall FUN_006e5aaa(int *param_1)

{
  *(undefined1 *)((int)param_1 + 0x269) = 0;
  FUN_00781214();
                    /* WARNING: Could not recover jumptable at 0x006e5abe. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x184))();
  return;
}


