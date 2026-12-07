/// Common addressing mode definitions used by the 6502 architecture.

#pragma once

enum addressing_modes {
  IMPLIED,
  IMMEDIATE,
  ACCUMULATOR,
  ZERO_PAGE,
  ZERO_PAGE_X,
  ZERO_PAGE_Y,
  ABSOLUTE,
  ABSOLUTE_X,
  ABSOLUTE_Y,
  INDIRECT,
  INDIRECT_X,
  INDIRECT_Y,
  RELATIVE
};