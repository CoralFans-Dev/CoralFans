#pragma once

#include "mc/world/actor/player/Player.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/level/BlockSource.h"


namespace coral_fans::functions {

std::string                  getBlockData(BlockSource&, BlockPos);
std::pair<std::string, bool> getBlockNbt(uint64, BlockSource&, BlockPos, std::string);
std::pair<std::string, bool> getEntityData(Actor*);
std::pair<std::string, bool> getEntityNbt(Actor*, std::string);
enum class ConnectionView { Both, From, To };
std::pair<std::string, bool>
showRedstoneComponentsInfo(Dimension&, BlockPos&, uint64, ConnectionView view = ConnectionView::Both);
std::pair<std::string, bool> getItemNbt(ItemStack const&, std::string);
void                         highlightBlockEntity(Player*, int, int);
std::pair<std::string, bool> highlightRaidOmen(Player&);

} // namespace coral_fans::functions
