#pragma once
#include "wire.h"
namespace coop {
// The high bit of the canonical body denotes an ordered inventory trailer.
// Large trailers use sparse totals to stay inside the existing page budget.
constexpr unsigned InventoryFlag=128, SparseStockFlag=64;
unsigned inventoryMask(const Session &);
void writeInventory(Write &,const Session &,unsigned mask);
bool readInventory(Read &,State &,Actor (&)[4],bool extended,unsigned slotsOnly);
}
