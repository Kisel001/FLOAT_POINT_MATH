//
// main.c
//
//      Copyright (C) Ivan Pashkov, M3138. All rights reserved.
//
// Utility for working with float point numbers.
// Main implementation module.
// 
// DATE: 10.10.2025
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
//
// Base definitions and functions block
//
//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+


typedef int INT;
typedef long long INT64;
typedef unsigned long long UINT64;
typedef unsigned int UINT32;
typedef unsigned short UINT16;
typedef char CHAR;
#define VOID void

typedef struct tagFLOAT32 FLOAT32;
struct tagFLOAT32
{
  INT64 Sign;
  INT64 Exp;
  UINT64 Mnt;
};

typedef struct tagFLOAT16 FLOAT16;
struct tagFLOAT16
{
  INT64 Sign;
  INT64 Exp;
  UINT64 Mnt;
};

typedef struct tagUINT128 UINT128;
struct tagUINT128
{
  UINT64 A1, A2;
};

typedef enum tagFLOAT_ROUNDING_MODE FLOAT_ROUNDING_MODE;
enum tagFLOAT_ROUNDING_MODE
{
  TOWARD_ZERO = 0,
  TOWARD_NEAREST_EVEN = 1,
  TOWARD_POS_INFINITY = 2,
  TOWARD_NEG_INFINITY = 3,
  UNDEFINED = 0xFFFFFFFF
};

#define MAX_DIV_POWER 56ULL

#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))

UINT128 GetUint128(UINT64 M1)
{
  UINT128 res = {M1, 0};

  return res;
}

VOID ShiftLeftUint128(UINT128 *Num)
{
  Num->A2 <<= 1;
  Num->A2 |= (Num->A1 >> 63);
  Num->A1 <<= 1;
}

VOID ShiftRightUint128(UINT128 *Num)
{
  Num->A1 >>= 1;
  Num->A1 |= (Num->A2 & 1);
  Num->A1 >>= 1;
}

UINT128 AddUint128(UINT128 N1, UINT128 N2)
{
  UINT128 res;

  res.A1 = N1.A1 + N2.A1;
  res.A2 = N1.A2 + N2.A2;
  if (res.A1 < N1.A1)
    res.A2++;

  return res;
}

UINT128 SubUint128(UINT128 N1, UINT128 N2)
{
  UINT128 res;

  res.A1 = N1.A1 - N2.A1;
  res.A2 = N1.A2 - N2.A2;
  
  if (res.A1 > N1.A1)
    res.A2--;

  return res;
}

UINT64 GetBit(UINT64 Value, UINT64 I)
{
  if (I >= 64)
    return 0;
  return (Value >> I) & 1ULL;
}

UINT64 GetLength(UINT64 Num)
{
  UINT64 i = 0;

  while (Num != 0)
  {
    Num >>= 1;
    i++;
  }

  return i;
}

UINT64 GetLengthUint128(UINT128 M)
{
  if (M.A2 != 0)
    return GetLength(M.A2) + 64;
  return GetLength(M.A1);
}

UINT64 DivWithRounding(UINT64 Fst, UINT64 Snd, UINT64 Sign, FLOAT_ROUNDING_MODE Mode)
{
  if (Mode == TOWARD_ZERO)
  {
    Fst /= Snd;
  }
  else if (Mode == TOWARD_NEAREST_EVEN)
  {
    UINT64 d = Fst % Snd;
    UINT64 IsInteger = Fst / Snd; 

    if (2 * d == Snd)
    {
      Fst /= Snd;
      Fst += (IsInteger % 2);
    }
    else if (2 * d > Snd)
    {
      Fst /= Snd;
      Fst++;
    }
    else
    {
      Fst /= Snd;
    }
  }
  else if (Mode == TOWARD_POS_INFINITY)
  {
    UINT64 d = Fst % Snd;
    Fst /= Snd;

    if (d != 0)
    {
      Fst += !Sign;
    }
  }
  else
  {
    UINT64 d = Fst % Snd;
    Fst /= Snd;

    if (d != 0)
    {
      Fst += Sign;
    }
  }

  return Fst;
}


//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
//
// Float32 functions block
//
//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

#define FLOAT32_BIAS 127
#define FLOAT32_MNT_SIZE 24ULL
#define FLOAT32_MNT_MASK ((1ULL << (FLOAT32_MNT_SIZE)) - 1)
#define FLOAT32_MNT_SHIFT_SIZE 23ULL
#define FLOAT32_MNT_SHIFT (1ULL << FLOAT32_MNT_SHIFT_SIZE)
#define FLOAT32_EXP_SIZE 8
#define FLOAT32_EXP_MAX ((1 << FLOAT32_EXP_SIZE) - 1)
#define FLOAT32_EXP_MIN 1

FLOAT32 GetFloat32(UINT32 FltCode)
{
  FLOAT32 Flt;

  Flt.Sign = (FltCode & 0x80000000U) >> 31U;
  Flt.Exp = (FltCode & 0x7F800000U) >> 23U;
  Flt.Mnt = (FltCode & 0x007FFFFFU);

  if (Flt.Exp == 0)
  {
    Flt.Exp = 1;
  }
  else if (Flt.Exp != FLOAT32_EXP_MAX)
  {
    Flt.Mnt |= 0x00800000U;
  }

  return Flt;
}

UINT32 GetCodeOfFloat32( FLOAT32 Flt )
{
  if (GetLength(Flt.Mnt) == 24)
  {
    Flt.Mnt &= 0x007FFFFFU;
    
    UINT32 Code = 0;
    
    Code |= Flt.Sign;
    Code <<= 8U;
    Code |= Flt.Exp;
    Code <<= 23U;
    Code |= Flt.Mnt;
    return Code;
  }
  else if (Flt.Exp == 1)
  {
    UINT32 Code = 0;

    Code |= Flt.Sign;
    Code <<= 8U;
    Code <<= 23U;
    Code |= Flt.Mnt;
    return Code;
  }
  else
  {
    UINT32 Code = 0;

    Code |= Flt.Sign;
    Code <<= 8U;
    Code |= Flt.Exp;
    Code <<= 23U;
    Code |= Flt.Mnt;
    return Code;
  }
}

// Flt1 > Flt2 ? 1 : Flt1 < Flt2 ? -1 : 0
INT AbsCmpFloat32(FLOAT32 Flt1, FLOAT32 Flt2)
{
  return
    Flt1.Exp > Flt2.Exp ? 1 :
    Flt1.Exp < Flt2.Exp ? -1 :
    Flt1.Mnt > Flt2.Mnt ? 1 :
    Flt1.Mnt < Flt2.Mnt ? -1 :
    0;
}

INT IsNanFloat32(FLOAT32 Flt)
{
  return Flt.Exp == FLOAT32_EXP_MAX && Flt.Mnt != 0;
}

INT IsInfFloat32(FLOAT32 Flt)
{
  return Flt.Exp == FLOAT32_EXP_MAX && Flt.Mnt == 0;
}

INT IsZeroFloat32(FLOAT32 Flt)
{
  return Flt.Exp == 1 && Flt.Mnt == 0;
}

FLOAT32 GetQuietNanFloat32(INT64 Sign)
{
  FLOAT32 Flt = {0};

  Flt.Sign = Sign;
  Flt.Mnt = 1 << (FLOAT32_MNT_SHIFT_SIZE - 1);
  Flt.Exp = FLOAT32_EXP_MAX;

  return Flt;
}

FLOAT32 GetSignalingNanFloat32(INT64 Sign)
{
  FLOAT32 Flt;

  Flt.Sign = Sign;
  Flt.Mnt = 1;
  Flt.Exp = FLOAT32_EXP_MAX;

  return Flt;
}

FLOAT32 GetMaxFloat32(INT64 Sign)
{
  FLOAT32 Res;

  Res.Exp = FLOAT32_EXP_MAX - 1;
  Res.Sign = Sign;
  Res.Mnt = (1 << (FLOAT32_MNT_SHIFT_SIZE + 1)) - 1;

  return Res;
}

FLOAT32 GetInfFloat32(INT64 Sign)
{
  FLOAT32 Res;

  Res.Exp = FLOAT32_EXP_MAX;
  Res.Sign = Sign;
  Res.Mnt = 0;

  return Res;
}

FLOAT32 GetZeroFloat32(INT64 Sign)
{
  FLOAT32 Res;

  Res.Exp = 0;
  Res.Sign = Sign;
  Res.Mnt = 0;

  return Res;
}

FLOAT32 NormalizeFloat32(FLOAT32 Flt, FLOAT_ROUNDING_MODE Mode)
{
  UINT64 l;
  INT flag = 1;

  while (flag && ((l = GetLength(Flt.Mnt)) > FLOAT32_MNT_SIZE))
  {
    UINT64 del = l - FLOAT32_MNT_SIZE;
    if (Flt.Exp <= 0)
    {
      if (del < (UINT64)(1 - Flt.Exp))
      {
        del = min((UINT64)(1 - Flt.Exp), 60);
        flag = 0;
      }
    }
    Flt.Mnt = DivWithRounding(Flt.Mnt, (1ULL << del), Flt.Sign, Mode);
    Flt.Exp += del;
  }

  if ((l = GetLength(Flt.Mnt)) < FLOAT32_MNT_SIZE)
  {
    l = FLOAT32_MNT_SIZE - l;
    Flt.Mnt <<= l;
    Flt.Exp -= l;
  }

  if (Flt.Exp <= 0)
  {
    l = (UINT64)(1 - Flt.Exp);
    l = min(l, 50ULL);
    Flt.Mnt = DivWithRounding(Flt.Mnt, (1ULL << l), Flt.Sign, Mode);
    Flt.Exp = 1;
    flag = 0;
  }

  if (Flt.Exp >= FLOAT32_EXP_MAX)
  {
    if (Mode == TOWARD_POS_INFINITY && Flt.Sign == 1 ||
        Mode == TOWARD_NEG_INFINITY && Flt.Sign == 0 ||
        Mode == TOWARD_ZERO)
      return GetMaxFloat32(Flt.Sign);
    return GetInfFloat32(Flt.Sign);
  }

  // Finally, return result value.
  return Flt;
}

FLOAT32 ProcessNan2Float32(FLOAT32 Flt1, FLOAT32 Flt2)
{
  if (IsNanFloat32(Flt1) && !IsNanFloat32(Flt2))
  {
    Flt1.Mnt |= 0x00400000U;
    return Flt1;
  }
  if (!IsNanFloat32(Flt1) && IsNanFloat32(Flt2))
  {
    Flt2.Mnt |= 0x00400000U;
    return Flt2;
  }
  Flt1.Mnt |= 0x00400000U;
  return Flt1;
}

FLOAT32 ProcessNan3Float32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT32 Flt3)
{
  FLOAT32 Res1 = ProcessNan2Float32(Flt1, Flt2);
  return ProcessNan2Float32(Res1, Flt3);
}

FLOAT32 AddInternalFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  if (AbsCmpFloat32(Flt1, Flt2) < 0)
  {
    FLOAT32 tmp = Flt1;
    Flt1 = Flt2;
    Flt2 = tmp;
  }

  INT64 Shift = Flt1.Exp - Flt2.Exp;

  if (Shift >= 26)
  {
    if (Mode == TOWARD_ZERO)
    {
      if (Flt1.Sign == 0 && Flt2.Sign == 1)
        Flt1.Mnt -= 1;
      else if (Flt1.Sign == 1 && Flt2.Sign == 0)
        Flt1.Mnt -= 1;
    }
    else if (Mode == TOWARD_POS_INFINITY)
    {
      if (Flt1.Sign == 0 && Flt2.Sign == 0)
        Flt1.Mnt += 1;
      else if (Flt1.Sign == 1 && Flt2.Sign == 0)
        Flt1.Mnt -= 1;
    }
    else if (Mode == TOWARD_NEG_INFINITY)
    {
      if (Flt1.Sign == 0 && Flt2.Sign == 1)
        Flt1.Mnt -= 1;
      else if (Flt1.Sign == 1 && Flt2.Sign == 1)
        Flt1.Mnt += 1;
    }
    //Flt1.Mnt += DivWithRounding(Flt2.Mnt, 1ULL << (UINT64)26, Flt2.Sign, Mode);
    Flt1 = NormalizeFloat32(Flt1, Mode);
    return Flt1;
  }

  Flt1.Exp -= Shift;
  Flt1.Mnt <<= Shift;
  Flt1.Mnt += Flt2.Mnt;

  Flt1 = NormalizeFloat32(Flt1, Mode);

  return Flt1;
}

FLOAT32 SubInternalFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT_ROUNDING_MODE Mode, INT64 Sign)
{
  // This function should only be called for non-negative Flt1 > Flt2.
  //
  // Thus, we will perform subtraction in the simplest case: subtracting two
  // non-negative numbers whose result is a non-negative number.

  INT64 Shift = Flt1.Exp - Flt2.Exp;

  if (Shift >= 26)
  {
    if (Flt2.Mnt != 0)
    {
      if (Mode == TOWARD_ZERO)
        Flt1.Mnt--;
      else if (Mode == TOWARD_POS_INFINITY && Sign == 1)
        Flt1.Mnt--;
      else if (Mode == TOWARD_NEG_INFINITY && Sign == 0)
        Flt1.Mnt--;
    }

    Flt1.Sign = Sign;
    Flt1 = NormalizeFloat32(Flt1, Mode);
    return Flt1;
  }

  Flt1.Exp -= Shift;
  Flt1.Mnt <<= Shift;
  Flt1.Mnt -= Flt2.Mnt;

  Flt1.Sign = Sign;
  Flt1 = NormalizeFloat32(Flt1, Mode);

  return Flt1;
}

FLOAT32 AddFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  // Process nan
  if (IsNanFloat32(Flt1) || IsNanFloat32(Flt2))
    return ProcessNan2Float32(Flt1, Flt2);

  // Process infinity
  INT IsInf1 = IsInfFloat32(Flt1);
  INT IsInf2 = IsInfFloat32(Flt2);

  if (IsInf1 && !IsInf2)
    return Flt1;
  if (IsInf2 && !IsInf1)
    return Flt2;
  if (IsInf1 && IsInf2)
  {
    if (Flt1.Sign == Flt2.Sign)
      return Flt1;
    else
      return GetQuietNanFloat32(1);
  }

  // General case
  if (Flt1.Sign == Flt2.Sign)
    return AddInternalFloat32(Flt1, Flt2, Mode);

  UINT64 AddSign = 0;

  if (Flt1.Sign == 1 && Flt2.Sign == 0)
  {
    Flt1.Sign = 0;
    AddSign++;
  }
  else
    Flt2.Sign = 0;

  INT cmp = AbsCmpFloat32(Flt1, Flt2);

  if (cmp < 0)
  {
    FLOAT32 tmp = Flt1;
    Flt1 = Flt2;
    Flt2 = tmp;
    AddSign++;
  }
  if (cmp == 0)
  {
    return Mode == TOWARD_NEG_INFINITY ? GetZeroFloat32(1) : GetZeroFloat32(0);
  }

  FLOAT32 res = SubInternalFloat32(Flt1, Flt2, Mode, AddSign & 1);

  return res;
}

FLOAT32 SubFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  if (IsNanFloat32(Flt1) || IsNanFloat32(Flt2))
    return ProcessNan2Float32(Flt1, Flt2);

  Flt2.Sign ^= 1;

  return AddFloat32(Flt1, Flt2, Mode);
}

FLOAT32 MulFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  // Process infinity and nan
  if (IsNanFloat32(Flt1) || IsNanFloat32(Flt2))
    return ProcessNan2Float32(Flt1, Flt2);
  if (IsInfFloat32(Flt1))
  {
    if (IsZeroFloat32(Flt2))
      return GetQuietNanFloat32(1);
    return GetInfFloat32(Flt1.Sign ^ Flt2.Sign);
  }
  if (IsInfFloat32(Flt2))
  {
    if (IsZeroFloat32(Flt1))
      return GetQuietNanFloat32(1);
    return GetInfFloat32(Flt1.Sign ^ Flt2.Sign);
  }

  // Process the general case 
  FLOAT32 Result;

  Result.Exp = Flt1.Exp + Flt2.Exp - FLOAT32_BIAS - FLOAT32_MNT_SHIFT_SIZE;
  Result.Sign = Flt1.Sign ^ Flt2.Sign;
  Result.Mnt = Flt1.Mnt * Flt2.Mnt;

  return NormalizeFloat32(Result, Mode);
}

FLOAT32 DivFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  // Process infinity and nan
  if (IsNanFloat32(Flt1) || IsNanFloat32(Flt2))
    return ProcessNan2Float32(Flt1, Flt2);
  if (IsInfFloat32(Flt1))
  {
    if (IsInfFloat32(Flt2))
      return GetQuietNanFloat32(1);
    return GetInfFloat32(Flt1.Sign ^ Flt2.Sign);
  }
  if (IsInfFloat32(Flt2))
  {
    return GetZeroFloat32(Flt1.Sign ^ Flt2.Sign);
  }
  if (IsZeroFloat32(Flt2))
  {
    if (IsZeroFloat32(Flt1))
      return GetQuietNanFloat32(1);
    return GetInfFloat32(Flt1.Sign ^ Flt2.Sign);
  }

  FLOAT32 Result = {0};

  Result.Sign = Flt1.Sign ^ Flt2.Sign;

  // Get new length of flt1
  UINT64 L1 = GetLength(Flt1.Mnt);
  UINT64 L2 = GetLength(Flt2.Mnt);

  INT64 Exp;

  UINT64 Mnt = DivWithRounding(Flt1.Mnt << (L2 - L1 + FLOAT32_MNT_SHIFT_SIZE + 1), Flt2.Mnt, Result.Sign, Mode);

  if (GetLength(Mnt) == 24)
  {
    Exp = Flt1.Exp - Flt2.Exp + FLOAT32_BIAS - 1 + L1 - L2;
  }
  else
  {
    Mnt = DivWithRounding(Flt1.Mnt << (L2 - L1 + FLOAT32_MNT_SHIFT_SIZE), Flt2.Mnt, Result.Sign, Mode);
    Exp = Flt1.Exp - Flt2.Exp + FLOAT32_BIAS + L1 - L2;
  }

  Result.Mnt = Mnt;
  Result.Exp = Exp;

  Result = NormalizeFloat32(Result, Mode);

  return Result;
}

FLOAT32 MadFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT32 Flt3, FLOAT_ROUNDING_MODE Mode)
{
  return AddFloat32(MulFloat32(Flt1, Flt2, Mode), Flt3, Mode);
}

FLOAT32 FmaFloat32(FLOAT32 Flt1, FLOAT32 Flt2, FLOAT32 Flt3, FLOAT_ROUNDING_MODE Mode)
{
  if (IsNanFloat32(Flt1) || IsNanFloat32(Flt2) || IsNanFloat32(Flt3) ||
      IsInfFloat32(Flt1) || IsInfFloat32(Flt2) || IsInfFloat32(Flt3))
  {
    // In this case, the real values that would have been obtained without
    // rounding don't matter. So let's just call the Mad function - it'll
    // handle everything itself.
    return MadFloat32(Flt1, Flt2, Flt3, Mode);
  }

  FLOAT32 Result = {0};

  Result.Exp = Flt1.Exp + Flt2.Exp - FLOAT32_BIAS - FLOAT32_MNT_SHIFT_SIZE;
  Result.Sign = Flt1.Sign ^ Flt2.Sign;
  Result.Mnt = Flt1.Mnt * Flt2.Mnt;

  // Ok, lets to ADD
  UINT64 Sign = Result.Sign;

  if (AbsCmpFloat32(Result, Flt3) < 0)
  {
    FLOAT32 tmp = Result;
    Result = Flt3;
    Flt3 = tmp;
    if (Result.Sign != Flt3.Sign)
      Sign = 1 - Sign;
  }

  INT64 Shift = Result.Exp - Flt3.Exp;

  if (Shift >= 50)
  {
    if (Mode == TOWARD_ZERO)
    {
      if (Result.Sign == 0 && Flt3.Sign == 1)
        Result.Mnt -= 1;
      else if (Result.Sign == 1 && Flt3.Sign == 0)
        Result.Mnt -= 1;
    }
    else if (Mode == TOWARD_POS_INFINITY)
    {
      if (Result.Sign == 0 && Flt3.Sign == 0)
        Result.Mnt += 1;
      else if (Result.Sign == 1 && Flt3.Sign == 0)
        Result.Mnt -= 1;
    }
    else if (Mode == TOWARD_NEG_INFINITY)
    {
      if (Result.Sign == 0 && Flt3.Sign == 1)
        Result.Mnt -= 1;
      else if (Result.Sign == 1 && Flt3.Sign == 1)
        Result.Mnt += 1;
    }
    Result = NormalizeFloat32(Result, Mode);
    return Result;
  }

  UINT128 Mnt1 = GetUint128(Result.Mnt);
  UINT128 Mnt2 = GetUint128(Flt3.Mnt);

  for (int i = 0; i < Shift; i++)
  {
    ShiftLeftUint128(&Mnt1);
    Result.Exp--;
  }

  if ((Mnt1.A2 < Mnt2.A2) || (Mnt1.A2 == Mnt2.A2 && Mnt1.A1 < Mnt2.A1))
  {
    UINT128 tmp = Mnt1;
    Mnt1 = Mnt2;
    Mnt2 = tmp;
    if (Result.Sign != Flt3.Sign)
      Sign = 1 - Sign;
  }

  UINT128 Rs = Result.Sign == Flt3.Sign ? AddUint128(Mnt1, Mnt2) : SubUint128(Mnt1, Mnt2);
  INT64 l = GetLengthUint128(Rs);
  INT64 NeedToDelete = l - (INT64)FLOAT32_MNT_SIZE;

  if (NeedToDelete > 0)
  {
    if (NeedToDelete < 64)
    {
      Rs.A1 = DivWithRounding(Rs.A1, 1ULL << NeedToDelete, Sign, Mode);
      Rs.A1 += ((Rs.A2) << (64 - NeedToDelete));
    }
    else if (NeedToDelete == 64)
    {
      if (Mode == TOWARD_ZERO)
      {
        Rs.A1 = Rs.A2;
      }
      else if (Mode == TOWARD_NEAREST_EVEN)
      {
        if (Rs.A1 > 0x8000000000000000ULL)
          Rs.A1 = Rs.A2 + 1;
        else if (Rs.A1 < 0x8000000000000000ULL)
          Rs.A1 = Rs.A2;
        else
          Rs.A1 = Rs.A2 + (Rs.A2 % 2);
      }
      else if (Mode == TOWARD_POS_INFINITY)
      {
        UINT64 Tmp = Rs.A1 != 0;

        Rs.A1 = Rs.A2;
        if (Tmp)
          Rs.A1 += !Sign;
      }
      else
      {
        UINT64 Tmp = Rs.A1 != 0;
        Rs.A1 = Rs.A2;
        if (Tmp)
          Rs.A1 += Sign;
      }
    }
    else
    {
      UINT64 NTD2 = NeedToDelete - 64;
      if (Mode == TOWARD_ZERO)
      {
        Rs.A1 = Rs.A2 / (1ULL << NTD2);
      }
      else if (Mode == TOWARD_NEAREST_EVEN)
      {
        UINT64 d = Rs.A2 % (1ULL << NTD2);
        UINT64 IsInteger = Rs.A2 / (1ULL << NTD2);

        if (2 * d >= (1ULL << NTD2) && Rs.A1 != 0)
          Rs.A1 = Rs.A2 / (1ULL << NTD2) + 1;
        else if (2 * d < (1ULL << NTD2))
          Rs.A1 = Rs.A2 / (1ULL << NTD2);
        else
          Rs.A1 = Rs.A2 / (1ULL << NTD2) + (IsInteger % 2);
      }
      else if (Mode == TOWARD_POS_INFINITY)
      {
        UINT64 Tmp = Rs.A1 != 0 || (Rs.A2 % (1ULL << NTD2));

        Rs.A1 = Rs.A2 / (1ULL << NTD2);
        if (Tmp)
          Rs.A1 += !Sign;
      }
      else
      {
        UINT64 Tmp = Rs.A1 != 0 || (Rs.A2 % (1ULL << NTD2));

        Rs.A1 = Rs.A2 / (1ULL << NTD2);
        if (Tmp)
          Rs.A1 += Sign;
      }
    }
    Result.Exp += NeedToDelete;
  }

  Result.Mnt = Rs.A1;
  Result.Sign = Sign;
  Result = NormalizeFloat32(Result, Mode);

  return Result;
}

VOID PrintFloat32(FLOAT32 Flt, FLOAT_ROUNDING_MODE Mode)
{
  UINT64 l; 
  UINT32 Code = GetCodeOfFloat32(Flt);

  if (IsNanFloat32(Flt))
    printf("nan");
  else if (IsInfFloat32(Flt))
  {
    if (Flt.Sign)
      putchar('-');
    printf("inf");
  }
  else
  {
    if (Flt.Mnt != 0)
    {
      // First, let's get the number in normalized form
      if ((l = GetLength(Flt.Mnt)) < FLOAT32_MNT_SIZE)
      {
        Flt.Mnt <<= (FLOAT32_MNT_SIZE - l);
        Flt.Exp -= (INT)FLOAT32_MNT_SIZE - l;
      }
    }

    if (Flt.Sign)
      putchar('-');
    if (Flt.Mnt & 0x00800000ULL)
      printf("0x1.");
    else
      printf("0x0.");
    printf("%06llx", (Flt.Mnt & 0x007FFFFFU) << 1);
    putchar('p');
    
    if (Flt.Mnt == 0)
    {
      printf("+0");
    }
    else
    {
      Flt.Exp -= FLOAT32_BIAS;
      if (Flt.Exp >= 0)
        putchar('+');
      printf("%lld", Flt.Exp);
    }
  }

  putchar(' ');
  printf("0x%08X\n", Code);
}

#undef FLOAT32_BIAS
#undef FLOAT32_MNT_SIZE
#undef FLOAT32_MNT_MASK
#undef FLOAT32_MNT_SHIFT_SIZE
#undef FLOAT32_MNT_SHIFT
#undef FLOAT32_EXP_SIZE
#undef FLOAT32_EXP_MAX
#undef FLOAT32_EXP_MIN


//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
//
// Float16 functions block
//
//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+


#define FLOAT16_BIAS 15
#define FLOAT16_MNT_SIZE 11ULL
#define FLOAT16_MNT_MASK ((1ULL << (FLOAT16_MNT_SIZE)) - 1)
#define FLOAT16_MNT_SHIFT_SIZE 10ULL
#define FLOAT16_MNT_SHIFT (1ULL << FLOAT16_MNT_SHIFT_SIZE)
#define FLOAT16_EXP_SIZE 5
#define FLOAT16_EXP_MAX ((1 << FLOAT16_EXP_SIZE) - 1)
#define FLOAT16_EXP_MIN 1

FLOAT16 GetFloat16(UINT32 FltCode)
{
  FLOAT16 Flt;

  Flt.Sign = (FltCode & 0x8000U) >> 15U;
  Flt.Exp = (FltCode & 0x7C00U) >> 10U;
  Flt.Mnt = (FltCode & 0x03FFU);

  if (Flt.Exp == 0)
  {
    Flt.Exp = 1;
  }
  else if (Flt.Exp != FLOAT16_EXP_MAX)
  {
    Flt.Mnt |= 0x0400U;
  }

  return Flt;
}

UINT32 GetCodeOfFloat16(FLOAT16 Flt)
{
  if (GetLength(Flt.Mnt) == 11)
  {
    Flt.Mnt &= 0x03FFU;

    UINT32 Code = 0;

    Code |= Flt.Sign;
    Code <<= 5U;
    Code |= Flt.Exp;
    Code <<= 10U;
    Code |= Flt.Mnt;
    return Code;
  }
  else if (Flt.Exp == 1)
  {
    UINT32 Code = 0;

    Code |= Flt.Sign;
    Code <<= 5U;
    Code <<= 10U;
    Code |= Flt.Mnt;
    return Code;
  }
  else
  {
    UINT32 Code = 0;

    Code |= Flt.Sign;
    Code <<= 5U;
    Code |= Flt.Exp;
    Code <<= 10U;
    Code |= Flt.Mnt;
    return Code;
  }
}

// Flt1 > Flt2 ? 1 : Flt1 < Flt2 ? -1 : 0
INT AbsCmpFloat16(FLOAT16 Flt1, FLOAT16 Flt2)
{
  return
    Flt1.Exp > Flt2.Exp ? 1 :
    Flt1.Exp < Flt2.Exp ? -1 :
    Flt1.Mnt > Flt2.Mnt ? 1 :
    Flt1.Mnt < Flt2.Mnt ? -1 :
    0;
}

INT IsNanFloat16(FLOAT16 Flt)
{
  return Flt.Exp == FLOAT16_EXP_MAX && Flt.Mnt != 0;
}

INT IsInfFloat16(FLOAT16 Flt)
{
  return Flt.Exp == FLOAT16_EXP_MAX && Flt.Mnt == 0;
}

INT IsZeroFloat16(FLOAT16 Flt)
{
  return Flt.Exp == 1 && Flt.Mnt == 0;
}

FLOAT16 GetQuietNanFloat16(INT64 Sign)
{
  FLOAT16 Flt = {0};

  Flt.Sign = Sign;
  Flt.Mnt = 1 << (FLOAT16_MNT_SHIFT_SIZE - 1);
  Flt.Exp = FLOAT16_EXP_MAX;

  return Flt;
}

FLOAT16 GetSignalingNanFloat16(INT64 Sign)
{
  FLOAT16 Flt;

  Flt.Sign = Sign;
  Flt.Mnt = 1;
  Flt.Exp = FLOAT16_EXP_MAX;

  return Flt;
}

FLOAT16 GetMaxFloat16(INT64 Sign)
{
  FLOAT16 Res;

  Res.Exp = FLOAT16_EXP_MAX - 1;
  Res.Sign = Sign;
  Res.Mnt = (1 << (FLOAT16_MNT_SHIFT_SIZE + 1)) - 1;

  return Res;
}

FLOAT16 GetInfFloat16(INT64 Sign)
{
  FLOAT16 Res;

  Res.Exp = FLOAT16_EXP_MAX;
  Res.Sign = Sign;
  Res.Mnt = 0;

  return Res;
}

FLOAT16 GetZeroFloat16(INT64 Sign)
{
  FLOAT16 Res;

  Res.Exp = 0;
  Res.Sign = Sign;
  Res.Mnt = 0;

  return Res;
}

FLOAT16 NormalizeFloat16(FLOAT16 Flt, FLOAT_ROUNDING_MODE Mode)
{
  UINT64 l;
  INT flag = 1;

  while (flag && ((l = GetLength(Flt.Mnt)) > FLOAT16_MNT_SIZE))
  {
    UINT64 del = l - FLOAT16_MNT_SIZE;
    if (Flt.Exp <= 0)
    {
      if (del < (UINT64)(1 - Flt.Exp))
      {
        del = (UINT64)(1 - Flt.Exp);
        flag = 0;
      }
    }
    Flt.Mnt = DivWithRounding(Flt.Mnt, (1ULL << del), Flt.Sign, Mode);
    Flt.Exp += del;
  }

  if ((l = GetLength(Flt.Mnt)) < FLOAT16_MNT_SIZE)
  {
    l = FLOAT16_MNT_SIZE - l;
    Flt.Mnt <<= l;
    Flt.Exp -= l;
  }

  if (Flt.Exp <= 0)
  {
    l = (UINT64)(1 - Flt.Exp);
    l = min(l, 50ULL);
    Flt.Mnt = DivWithRounding(Flt.Mnt, (1ULL << l), Flt.Sign, Mode);
    Flt.Exp = 1;
    flag = 0;
  }

  if (Flt.Exp >= FLOAT16_EXP_MAX)
  {
    if (Mode == TOWARD_POS_INFINITY && Flt.Sign == 1 ||
        Mode == TOWARD_NEG_INFINITY && Flt.Sign == 0 ||
        Mode == TOWARD_ZERO)
      return GetMaxFloat16(Flt.Sign);
    return GetInfFloat16(Flt.Sign);
  }

  // Finally, return result value.
  return Flt;
}

FLOAT16 ProcessNan2Float16(FLOAT16 Flt1, FLOAT16 Flt2)
{
  if (IsNanFloat16(Flt1) && !IsNanFloat16(Flt2))
  {
    Flt1.Mnt |= 0x0200U;
    return Flt1;
  }
  if (!IsNanFloat16(Flt1) && IsNanFloat16(Flt2))
  {
    Flt2.Mnt |= 0x0200U;
    return Flt2;
  }
  Flt1.Mnt |= 0x0200U;
  return Flt1;
}

FLOAT16 ProcessNan3Float16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT16 Flt3)
{
  FLOAT16 Res1 = ProcessNan2Float16(Flt1, Flt2);
  return ProcessNan2Float16(Res1, Flt3);
}

FLOAT16 AddInternalFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  if (AbsCmpFloat16(Flt1, Flt2) < 0)
  {
    FLOAT16 tmp = Flt1;
    Flt1 = Flt2;
    Flt2 = tmp;
  }

  INT64 Shift = Flt1.Exp - Flt2.Exp;

  if (Shift >= 26)
  {
    if (Mode == TOWARD_ZERO)
    {
      if (Flt1.Sign == 0 && Flt2.Sign == 1)
        Flt1.Mnt -= 1;
      else if (Flt1.Sign == 1 && Flt2.Sign == 0)
        Flt1.Mnt -= 1;
    }
    else if (Mode == TOWARD_POS_INFINITY)
    {
      if (Flt1.Sign == 0 && Flt2.Sign == 0)
        Flt1.Mnt += 1;
      else if (Flt1.Sign == 1 && Flt2.Sign == 0)
        Flt1.Mnt -= 1;
    }
    else if (Mode == TOWARD_NEG_INFINITY)
    {
      if (Flt1.Sign == 0 && Flt2.Sign == 1)
        Flt1.Mnt -= 1;
      else if (Flt1.Sign == 1 && Flt2.Sign == 1)
        Flt1.Mnt += 1;
    }
    //Flt1.Mnt += DivWithRounding(Flt2.Mnt, 1ULL << (UINT64)26, Flt2.Sign, Mode);
    Flt1 = NormalizeFloat16(Flt1, Mode);
    return Flt1;
  }

  Flt1.Exp -= Shift;
  Flt1.Mnt <<= Shift;
  Flt1.Mnt += Flt2.Mnt;

  Flt1 = NormalizeFloat16(Flt1, Mode);

  return Flt1;
}

FLOAT16 SubInternalFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT_ROUNDING_MODE Mode, INT64 Sign)
{
  // This function should only be called for non-negative Flt1 > Flt2.
  //
  // Thus, we will perform subtraction in the simplest case: subtracting two
  // non-negative numbers whose result is a non-negative number.

  INT64 Shift = Flt1.Exp - Flt2.Exp;

  if (Shift >= 26)
  {
    if (Flt2.Mnt != 0)
    {
      if (Mode == TOWARD_ZERO)
        Flt1.Mnt--;
      else if (Mode == TOWARD_POS_INFINITY && Sign == 1)
        Flt1.Mnt--;
      else if (Mode == TOWARD_NEG_INFINITY && Sign == 0)
        Flt1.Mnt--;
    }

    Flt1.Sign = Sign;
    Flt1 = NormalizeFloat16(Flt1, Mode);
    return Flt1;
  }

  Flt1.Exp -= Shift;
  Flt1.Mnt <<= Shift;
  Flt1.Mnt -= Flt2.Mnt;

  Flt1.Sign = Sign;
  Flt1 = NormalizeFloat16(Flt1, Mode);

  return Flt1;
}

FLOAT16 AddFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  // Process nan
  if (IsNanFloat16(Flt1) || IsNanFloat16(Flt2))
    return ProcessNan2Float16(Flt1, Flt2);

  // Process infinity
  INT IsInf1 = IsInfFloat16(Flt1);
  INT IsInf2 = IsInfFloat16(Flt2);

  if (IsInf1 && !IsInf2)
    return Flt1;
  if (IsInf2 && !IsInf1)
    return Flt2;
  if (IsInf1 && IsInf2)
  {
    if (Flt1.Sign == Flt2.Sign)
      return Flt1;
    else
      return GetQuietNanFloat16(1);
  }

  // General case
  if (Flt1.Sign == Flt2.Sign)
    return AddInternalFloat16(Flt1, Flt2, Mode);

  UINT64 AddSign = 0;

  if (Flt1.Sign == 1 && Flt2.Sign == 0)
  {
    Flt1.Sign = 0;
    AddSign++;
  }
  else
    Flt2.Sign = 0;

  INT cmp = AbsCmpFloat16(Flt1, Flt2);

  if (cmp < 0)
  {
    FLOAT16 tmp = Flt1;
    Flt1 = Flt2;
    Flt2 = tmp;
    AddSign++;
  }
  if (cmp == 0)
  {
    return Mode == TOWARD_NEG_INFINITY ? GetZeroFloat16(1) : GetZeroFloat16(0);
  }

  FLOAT16 res = SubInternalFloat16(Flt1, Flt2, Mode, AddSign & 1);

  return res;
}

FLOAT16 SubFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  if (IsNanFloat16(Flt1) || IsNanFloat16(Flt2))
    return ProcessNan2Float16(Flt1, Flt2);

  Flt2.Sign ^= 1;

  return AddFloat16(Flt1, Flt2, Mode);
}

FLOAT16 MulFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  // Process infinity and nan
  if (IsNanFloat16(Flt1) || IsNanFloat16(Flt2))
    return ProcessNan2Float16(Flt1, Flt2);
  if (IsInfFloat16(Flt1))
  {
    if (IsZeroFloat16(Flt2))
      return GetQuietNanFloat16(1);
    return GetInfFloat16(Flt1.Sign ^ Flt2.Sign);
  }
  if (IsInfFloat16(Flt2))
  {
    if (IsZeroFloat16(Flt1))
      return GetQuietNanFloat16(1);
    return GetInfFloat16(Flt1.Sign ^ Flt2.Sign);
  }

  // Process the general case 
  FLOAT16 Result;

  Result.Exp = Flt1.Exp + Flt2.Exp - FLOAT16_BIAS - FLOAT16_MNT_SHIFT_SIZE;
  Result.Sign = Flt1.Sign ^ Flt2.Sign;
  Result.Mnt = Flt1.Mnt * Flt2.Mnt;

  return NormalizeFloat16(Result, Mode);
}

FLOAT16 DivFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT_ROUNDING_MODE Mode)
{
  // Process infinity and nan
  if (IsNanFloat16(Flt1) || IsNanFloat16(Flt2))
    return ProcessNan2Float16(Flt1, Flt2);
  if (IsInfFloat16(Flt1))
  {
    if (IsInfFloat16(Flt2))
      return GetQuietNanFloat16(1);
    return GetInfFloat16(Flt1.Sign ^ Flt2.Sign);
  }
  if (IsInfFloat16(Flt2))
  {
    return GetZeroFloat16(Flt1.Sign ^ Flt2.Sign);
  }
  if (IsZeroFloat16(Flt2))
  {
    if (IsZeroFloat16(Flt1))
      return GetQuietNanFloat16(1);
    return GetInfFloat16(Flt1.Sign ^ Flt2.Sign);
  }

  FLOAT16 Result = {0};

  Result.Sign = Flt1.Sign ^ Flt2.Sign;

  // Get new length of flt1
  UINT64 L1 = GetLength(Flt1.Mnt);
  UINT64 L2 = GetLength(Flt2.Mnt);

  INT64 Exp;
  UINT64 Mnt = DivWithRounding(Flt1.Mnt << (L2 - L1 + FLOAT16_MNT_SHIFT_SIZE + 1), Flt2.Mnt, Result.Sign, Mode);

  if (GetLength(Mnt) == 11)
  {
    Exp = Flt1.Exp - Flt2.Exp + FLOAT16_BIAS - 1 + L1 - L2;
  }
  else
  {
    Mnt = DivWithRounding(Flt1.Mnt << (L2 - L1 + FLOAT16_MNT_SHIFT_SIZE), Flt2.Mnt, Result.Sign, Mode);
    Exp = Flt1.Exp - Flt2.Exp + FLOAT16_BIAS + L1 - L2;
  }

  Result.Mnt = Mnt;
  Result.Exp = Exp;

  Result = NormalizeFloat16(Result, Mode);

  return Result;
}

FLOAT16 MadFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT16 Flt3, FLOAT_ROUNDING_MODE Mode)
{
  return AddFloat16(MulFloat16(Flt1, Flt2, Mode), Flt3, Mode);
}

FLOAT16 FmaFloat16(FLOAT16 Flt1, FLOAT16 Flt2, FLOAT16 Flt3, FLOAT_ROUNDING_MODE Mode)
{
  if (IsNanFloat16(Flt1) || IsNanFloat16(Flt2) || IsNanFloat16(Flt3) ||
      IsInfFloat16(Flt1) || IsInfFloat16(Flt2) || IsInfFloat16(Flt3))
  {
    // In this case, the real values that would have been obtained without
    // rounding don't matter. So let's just call the Mad function - it'll
    // handle everything itself.
    return MadFloat16(Flt1, Flt2, Flt3, Mode);
  }

  FLOAT16 Result = {0};

  Result.Exp = Flt1.Exp + Flt2.Exp - FLOAT16_BIAS - FLOAT16_MNT_SHIFT_SIZE;
  Result.Sign = Flt1.Sign ^ Flt2.Sign;
  Result.Mnt = Flt1.Mnt * Flt2.Mnt;

  // Ok, lets to ADD
  UINT64 Sign = Result.Sign;

  if (AbsCmpFloat16(Result, Flt3) < 0)
  {
    FLOAT16 tmp = Result;
    Result = Flt3;
    Flt3 = tmp;
    if (Result.Sign != Flt3.Sign)
      Sign = 1 - Sign;
  }

  INT64 Shift = Result.Exp - Flt3.Exp;

  if (Shift >= 50)
  {
    if (Mode == TOWARD_ZERO)
    {
      if (Result.Sign == 0 && Flt3.Sign == 1)
        Result.Mnt -= 1;
      else if (Result.Sign == 1 && Flt3.Sign == 0)
        Result.Mnt -= 1;
    }
    else if (Mode == TOWARD_POS_INFINITY)
    {
      if (Result.Sign == 0 && Flt3.Sign == 0)
        Result.Mnt += 1;
      else if (Result.Sign == 1 && Flt3.Sign == 0)
        Result.Mnt -= 1;
    }
    else if (Mode == TOWARD_NEG_INFINITY)
    {
      if (Result.Sign == 0 && Flt3.Sign == 1)
        Result.Mnt -= 1;
      else if (Result.Sign == 1 && Flt3.Sign == 1)
        Result.Mnt += 1;
    }
    Result = NormalizeFloat16(Result, Mode);
    return Result;
  }

  UINT128 Mnt1 = GetUint128(Result.Mnt);
  UINT128 Mnt2 = GetUint128(Flt3.Mnt);

  for (int i = 0; i < Shift; i++)
  {
    ShiftLeftUint128(&Mnt1);
    Result.Exp--;
  }

  if ((Mnt1.A2 < Mnt2.A2) || (Mnt1.A2 == Mnt2.A2 && Mnt1.A1 < Mnt2.A1))
  {
    UINT128 tmp = Mnt1;
    Mnt1 = Mnt2;
    Mnt2 = tmp;
    if (Result.Sign != Flt3.Sign)
      Sign = 1 - Sign;
  }

  UINT128 Rs = Result.Sign == Flt3.Sign ? AddUint128(Mnt1, Mnt2) : SubUint128(Mnt1, Mnt2);
  INT64 l = GetLengthUint128(Rs);
  INT64 NeedToDelete = l - (INT64)FLOAT16_MNT_SIZE;

  if (NeedToDelete > 0)
  {
    if (NeedToDelete < 64)
    {
      Rs.A1 = DivWithRounding(Rs.A1, 1ULL << NeedToDelete, Sign, Mode);
      Rs.A1 += ((Rs.A2) << (64 - NeedToDelete));
    }
    else if (NeedToDelete == 64)
    {
      if (Mode == TOWARD_ZERO)
      {
        Rs.A1 = Rs.A2;
      }
      else if (Mode == TOWARD_NEAREST_EVEN)
      {
        if (Rs.A1 > 0x8000000000000000ULL)
          Rs.A1 = Rs.A2 + 1;
        else if (Rs.A1 < 0x8000000000000000ULL)
          Rs.A1 = Rs.A2;
        else
          Rs.A1 = Rs.A2 + (Rs.A2 % 2);
      }
      else if (Mode == TOWARD_POS_INFINITY)
      {
        UINT64 Tmp = Rs.A1 != 0;

        Rs.A1 = Rs.A2;
        if (Tmp)
          Rs.A1 += !Sign;
      }
      else
      {
        UINT64 Tmp = Rs.A1 != 0;
        Rs.A1 = Rs.A2;
        if (Tmp)
          Rs.A1 += Sign;
      }
    }
    else
    {
      UINT64 NTD2 = NeedToDelete - 64;
      if (Mode == TOWARD_ZERO)
      {
        Rs.A1 = Rs.A2 / (1ULL << NTD2);
      }
      else if (Mode == TOWARD_NEAREST_EVEN)
      {
        UINT64 d = Rs.A2 % (1ULL << NTD2);
        UINT64 IsInteger = Rs.A2 / (1ULL << NTD2);

        if (2 * d >= (1ULL << NTD2) && Rs.A1 != 0)
          Rs.A1 = Rs.A2 / (1ULL << NTD2) + 1;
        else if (2 * d < (1ULL << NTD2))
          Rs.A1 = Rs.A2 / (1ULL << NTD2);
        else
          Rs.A1 = Rs.A2 / (1ULL << NTD2) + (IsInteger % 2);
      }
      else if (Mode == TOWARD_POS_INFINITY)
      {
        UINT64 Tmp = Rs.A1 != 0 || (Rs.A2 % (1ULL << NTD2));

        Rs.A1 = Rs.A2 / (1ULL << NTD2);
        if (Tmp)
          Rs.A1 += !Sign;
      }
      else
      {
        UINT64 Tmp = Rs.A1 != 0 || (Rs.A2 % (1ULL << NTD2));

        Rs.A1 = Rs.A2 / (1ULL << NTD2);
        if (Tmp)
          Rs.A1 += Sign;
      }
    }
    Result.Exp += NeedToDelete;
  }

  Result.Mnt = Rs.A1;
  Result.Sign = Sign;
  Result = NormalizeFloat16(Result, Mode);

  return Result;
}

VOID PrintFloat16(FLOAT16 Flt, FLOAT_ROUNDING_MODE Mode)
{
  UINT64 l;
  UINT32 Code = GetCodeOfFloat16(Flt);

  if (IsNanFloat16(Flt))
    printf("nan");
  else if (IsInfFloat16(Flt))
  {
    if (Flt.Sign)
      putchar('-');
    printf("inf");
  }
  else
  {
    if (Flt.Mnt != 0)
    {
      // First, let's get the number in normalized form
      if ((l = GetLength(Flt.Mnt)) < FLOAT16_MNT_SIZE)
      {
        Flt.Mnt <<= (FLOAT16_MNT_SIZE - l);
        Flt.Exp -= (INT)FLOAT16_MNT_SIZE - l;
      }
    }

    if (Flt.Sign)
      putchar('-');
    if (Flt.Mnt & 0x8400ULL)
      printf("0x1.");
    else
      printf("0x0.");
    printf("%03llx", (Flt.Mnt & 0x03FFU) << 2);
    putchar('p');

    if (Flt.Mnt == 0)
    {
      printf("+0");
    }
    else
    {
      Flt.Exp -= FLOAT16_BIAS;
      if (Flt.Exp >= 0)
        putchar('+');
      printf("%lld", Flt.Exp);
    }
  }

  putchar(' ');
  printf("0x%04X\n", Code);
}



//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
//
// Main and utility functions block
//
//-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+



INT main(INT argc, CHAR **argv)
{
  if (argc < 4 || argc > 7 || argc == 5)
  {
    fprintf(stderr, "Fail!");
    return 1;
  }
  CHAR flt = argv[1][0];

  FLOAT_ROUNDING_MODE Mode = argv[2][0] - '0';
  char op = argv[3][0];

  if (flt == 's')
  {
    if (op == 'f' || op == 'm')
    {
      UINT32 a1, b1, c1;
      if (argc != 7)
      {
        fprintf(stderr, "Fail!");
        return 1;
      }
      sscanf(argv[4], "%x", &a1);
      sscanf(argv[5], "%x", &b1);
      sscanf(argv[6], "%x", &c1);
    
      FLOAT32
        a = GetFloat32(a1),
        b = GetFloat32(b1),
        c = GetFloat32(c1),
        d;
    
      if (op == 'f')
        d = FmaFloat32(a, b, c, Mode);
      else
        d = MadFloat32(a, b, c, Mode);
    
      PrintFloat32(d, Mode);
    }
    else if (op == '+' || op == '-' || op == '*' || op == '/')
    {
      if (argc != 6)
      {
        fprintf(stderr, "Fail!");
        return 1;
      }
      UINT32 a1, b1;
      sscanf(argv[4], "%x", &a1);
      sscanf(argv[5], "%x", &b1);

      FLOAT32
        a = GetFloat32(a1),
        b = GetFloat32(b1),
        c;
    
      if (op == '+')
        c = AddFloat32(a, b, Mode);
      else if (op == '-')
        c = SubFloat32(a, b, Mode);
      else if (op == '*')
        c = MulFloat32(a, b, Mode);
      else
        c = DivFloat32(a, b, Mode);
      
      PrintFloat32(c, Mode);
    }
    else
    {
      if (argc != 4)
      {
        fprintf(stderr, "Fail!");
        return 1;
      }
      UINT32 a1;
      sscanf(argv[3], "%x", &a1);
    
      FLOAT32
        a = GetFloat32(a1);
    
      PrintFloat32(a, Mode);
    }
  }
  else
  {
    if (op == 'f' || op == 'm')
    {
      UINT32 a1, b1, c1;
      if (argc != 7)
      {
        fprintf(stderr, "Fail!");
        return 1;
      }
      sscanf(argv[4], "%x", &a1);
      sscanf(argv[5], "%x", &b1);
      sscanf(argv[6], "%x", &c1);

      FLOAT16
        a = GetFloat16(a1),
        b = GetFloat16(b1),
        c = GetFloat16(c1),
        d;

      if (op == 'f')
        d = FmaFloat16(a, b, c, Mode);
      else
        d = MadFloat16(a, b, c, Mode);

      PrintFloat16(d, Mode);
    }
    else if (op == '+' || op == '-' || op == '*' || op == '/')
    {
      if (argc != 6)
      {
        fprintf(stderr, "Fail!");
        return 1;
      }
      UINT32 a1, b1;
      sscanf(argv[4], "%x", &a1);
      sscanf(argv[5], "%x", &b1);

      FLOAT16
        a = GetFloat16(a1),
        b = GetFloat16(b1),
        c;

      if (op == '+')
        c = AddFloat16(a, b, Mode);
      else if (op == '-')
        c = SubFloat16(a, b, Mode);
      else if (op == '*')
        c = MulFloat16(a, b, Mode);
      else
        c = DivFloat16(a, b, Mode);

      PrintFloat16(c, Mode);
    }
    else
    {
      if (argc != 4)
      {
        fprintf(stderr, "Fail!");
        return 1;
      }
      UINT32 a1;
      sscanf(argv[3], "%x", &a1);

      FLOAT16
        a = GetFloat16(a1);

      PrintFloat16(a, Mode);
    }
  }
}

