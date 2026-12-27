#include "coral_fans/functions/data/Data.h"
#include "coral_fans/base/Utils.h"
#include "ll/api/i18n/I18n.h"
#include "mc/deps/core/math/Color.h"
#include "mc/deps/nbt/CompoundTag.h"
#include "mc/deps/nbt/Tag.h"
#include "mc/entity/components/GainedRaidOmenAtPositionComponent.h"
#include "mc/legacy/ActorUniqueID.h"
#include "mc/world/actor/Actor.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/item/SaveContextFactory.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/BlockSource.h"
#include "mc/world/level/block/Block.h"
#include "mc/world/level/block/actor/BlockActor.h"
#include "mc/world/level/block/actor/BlockActorType.h"
#include "mc/world/level/dimension/Dimension.h"
#include "mc/world/phys/AABB.h"
#include "mc/world/redstone/circuit/ChunkCircuitComponentList.h"
#include "mc/world/redstone/circuit/CircuitSceneGraph.h"
#include "mc/world/redstone/circuit/CircuitSystem.h"
#include "mc/world/redstone/circuit/components/BaseCircuitComponent.h"
#include "mc/world/redstone/circuit/components/CircuitComponentList.h"
#include "mc/world/redstone/circuit/components/SidePoweredComponent.h"


#include <algorithm>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace coral_fans::functions {

std::string getBlockData(BlockSource& blockSource, BlockPos blockPos) {
    using ll::i18n_literals::operator""_tr;
    const auto& block = blockSource.getBlock(blockPos);
    return "translate.data.info.block"_tr(
        blockPos.toString(),
        block.buildDescriptionName(),
        block.getTypeName(),
        block.getBlockItemId(),
        block.mNetworkId,
        block.mBlockType->getVariant(block),
        block.mBlockType->canInstatick(),
        block.mBlockType->mBlockEntityType != BlockActorType::Undefined,
        block.mBlockType->hasComparatorSignal()
            ? std::to_string(block.mBlockType->getComparatorSignal(blockSource, blockPos, block, 0))
            : "-"
    );
}

std::pair<std::string, bool> getBlockNbt(uint64 type, BlockSource& blockSource, BlockPos blockPos, std::string path) {
    using ll::i18n_literals::operator""_tr;
    std::unique_ptr<CompoundTag> tag   = std::make_unique<CompoundTag>();
    const auto&                  block = blockSource.getBlock(blockPos);
    if (type == 0) *tag = block.mSerializationId;
    if (type == 1) {
        auto blockEntity = blockSource.getBlockEntity(blockPos);
        if (blockEntity) blockEntity->save(*tag, *SaveContextFactory::createCloneSaveContext());
        else return {"translate.data.error.noblockentity"_tr(), false};
    }
    if (path.empty()) return {tag->toSnbt(SnbtFormat::PrettyChatPrint), true};
    else return utils::getNbtFromTag(*tag, path);
}

std::pair<std::string, bool> getEntityData(Actor* actor) {
    using ll::i18n_literals::operator""_tr;
    if (!actor) return {"translate.data.error.nullentity"_tr(), false};
    return {
        "translate.data.info.entity"_tr(
            actor->getNameTag(),
            actor->getTypeName(),
            actor->getOrCreateUniqueID().rawID,
            actor->getPosition().toString(),
            actor->getPosDelta().toString(),
            actor->getAABB().toString(),
            actor->isSurfaceMob()
        ),
        true
    };
}

std::pair<std::string, bool> getEntityNbt(Actor* actor, std::string path) {
    using ll::i18n_literals::operator""_tr;
    if (!actor) return {"translate.data.error.nullentity"_tr(), false};
    std::unique_ptr<CompoundTag> tag = std::make_unique<CompoundTag>();
    actor->save(*tag);
    if (path.empty()) return {tag->toSnbt(SnbtFormat::PrettyChatPrint), true};
    else return utils::getNbtFromTag(*tag, path);
}

// Match the actual input object even if its recorded source position is stale.
static bool referencesSource(BaseCircuitComponent const& consumer, BaseCircuitComponent const* source) {
    auto matches = [source](CircuitComponentList const& inputs) {
        return std::any_of(inputs.mComponents.begin(), inputs.mComponents.end(), [source](auto const& item) {
            return item.mComponent == source;
        });
    };
    if (matches(*consumer.mSources)) return true;
    auto const kind = consumer.getCircuitComponentType();
    if (kind == CircuitComponentType::ComparatorCapacitor || kind == CircuitComponentType::RepeaterCapacitor)
        return matches(*static_cast<SidePoweredComponent const&>(consumer).mSideComponents);
    return false;
}

std::pair<std::string, bool>
showRedstoneComponentsInfo(Dimension& dimension, BlockPos& pos, uint64 type, ConnectionView view) {
    auto&              circuitSys = dimension.mCircuitSystem;
    CircuitSceneGraph& graph      = circuitSys->mSceneGraph;
    if (type == 0) {
        // chunk
        auto     chunkPos = ChunkPos(pos);
        BlockPos chunkBlockPos{chunkPos.x * 16, 0, chunkPos.z * 16};
        auto     iter = graph.mActiveComponentsPerChunk.find(chunkBlockPos);
        if (iter != graph.mActiveComponentsPerChunk.end())
            for (auto& c : std::vector<::ChunkCircuitComponentList::Item>(iter->second.mComponents))
                utils::shortHighligntBlock((DimensionType)dimension.mId, c.mPos, mce::Color::BLUE(), 80);
        return {"", true};
    }
    using ll::i18n_literals::operator""_tr;
    auto it = graph.mAllComponents.find(pos);
    if (it == graph.mAllComponents.end() || !it->second)
        return {"translate.data.error.nocircuitcomponent"_tr(), false};
    auto component = it->second.get();
    if (type == 2) {
        // info
        auto& blockSource = dimension.getBlockSourceFromMainChunkSource();
        auto& block       = blockSource.getBlock(pos);
        return {
            "translate.data.info.redstone.info"_tr(
                component->getStrength(),
                component->isSecondaryPowered() ? "true" : "false",
                component->canConsumerPower() ? "true" : "false",
                component->canStopPower() ? "true" : "false",
                component->isHalfPulse() ? "true" : "false",
                component->mDirection,
                // "magic_enum::enum_name(component->mDirection)",
                block.mBlockType->hasComparatorSignal()
                    ? std::to_string(block.mBlockType->getComparatorSignal(blockSource, pos, block, 0))
                    : "-"
            ),
            true
        };
    }
    if (type == 1 || type == 3) {
        std::span<CircuitComponentList::Item const> sources;
        if (type == 1 || view != ConnectionView::To) sources = component->mSources->mComponents;
        // Resolve each source object once. Most can be found directly at mPos.
        std::unordered_map<BaseCircuitComponent const*, BlockPos const*> positions;
        size_t pending = 0;
        for (auto const& source : sources) {
            if (!source.mComponent) continue;
            auto [entry, inserted] = positions.try_emplace(source.mComponent, nullptr);
            if (inserted) ++pending;
            if (entry->second) continue;
            auto atPos = graph.mAllComponents.find(source.mPos);
            if (atPos != graph.mAllComponents.end() && atPos->second.get() == source.mComponent) {
                entry->second = &atPos->first;
                --pending;
            }
        }
        if (pending) {
            for (auto const& [location, owner] : graph.mAllComponents) {
                auto entry = positions.find(owner.get());
                if (entry == positions.end() || entry->second) continue;
                entry->second = &location;
                if (--pending == 0) break;
            }
        }

        // Pick the highest contributing input, keeping the original order on ties.
        bool const rail = component->getCircuitComponentGroupType() == CircuitComponentType::BaseRailTransporter
                       || component->getCircuitComponentType() == CircuitComponentType::BaseRailTransporter;
        auto primary = sources.end();
        int  best    = -2;
        for (auto it = sources.begin(); it != sources.end(); ++it) {
            auto found  = positions.find(it->mComponent);
            auto actual = found == positions.end() ? nullptr : found->second;
            int  strength = actual ? it->mComponent->getStrength() : 0;
            int  power    = strength - it->mDampening;
            int  score    = !actual ? -1 : (power <= 0 ? 0 : (rail ? it->mData : power));
            if (score > best) {
                primary = it;
                best    = score;
            }
        }

        if (type == 1) {
            std::string result = "translate.data.info.redstone.signal.title"_tr(component->getStrength());
            auto append = [&](auto const& source) {
                auto found  = positions.find(source.mComponent);
                auto actual = found == positions.end() ? nullptr : found->second;
                result += "translate.data.info.redstone.signal.info"_tr(
                    actual && *actual != source.mPos ? "!" : "-",
                    source.mPos.toString(),
                    actual ? actual->toString() : "?",
                    source.mDampening,
                    source.mDirectlyPowered ? "true" : "false",
                    actual ? std::to_string(source.mComponent->getStrength()) : "?"
                );
            };
            if (primary != sources.end()) append(*primary);
            for (auto it = sources.begin(); it != sources.end(); ++it)
                if (it != primary) append(*it);
            return {result, true};
        }

        auto const dim = (DimensionType)dimension.mId;
        enum Box : unsigned { MainComp = 1, MainPos = 2, AltComp = 4, AltPos = 8, Target = 16, Child = 32 };
        std::unordered_map<BlockPos, unsigned> boxes;
        boxes[pos] |= Target;
        if (view != ConnectionView::From) {
            // Association lists are keyed by position and can omit actual consumers.
            for (auto const& [location, owner] : graph.mAllComponents)
                if (owner && referencesSource(*owner, component)) boxes[location] |= Child;
        }

        for (auto it = sources.begin(); it != sources.end(); ++it) {
            auto found  = positions.find(it->mComponent);
            auto actual = found == positions.end() ? nullptr : found->second;
            bool main   = it == primary;
            if (actual) boxes[*actual] |= main ? MainComp : AltComp;
            if (!actual || *actual != it->mPos) boxes[it->mPos] |= main ? MainPos : AltPos;
        }

        // Concentric outlines keep shared positions visible without drawing duplicate boxes.
        for (auto const& [location, flags] : boxes) {
            float padding = 0;
            auto draw = [&](Box role, mce::Color const& color) {
                if (!(flags & role)) return;
                utils::shortHighligntBlock(dim, location, color, 80, padding);
                padding += 0.055f;
            };
            draw(MainComp, mce::Color::RED());
            draw(MainPos, mce::Color::BLUE());
            draw(AltComp, mce::Color(255, 85, 255));
            draw(AltPos, mce::Color(85, 255, 255));
            draw(Target, mce::Color::GREEN());
            draw(Child, mce::Color::YELLOW());
        }
        return {"", true};
    }
    return {"", false};
}

std::pair<std::string, bool> getItemNbt(ItemStack const& item, std::string path) {
    using ll::i18n_literals::operator""_tr;
    auto tag = item.save(*SaveContextFactory::createCloneSaveContext());
    if (path.empty()) {
        if (tag) return {tag->toSnbt(SnbtFormat::PrettyChatPrint), true};
        else return {"translate.data.error.geterror"_tr(), false};
    } else return utils::getNbtFromTag(*tag, path);
}

std::pair<std::string, bool> highlightRaidOmen(Player& player) {
    using ll::i18n_literals::operator""_tr;
    const auto omen = player.getEntityContext().tryGetComponent<GainedRaidOmenAtPositionComponent>();
    if (!omen) return {"translate.data.error.noRaidOmen"_tr(player.getRealName()), false};

    const BlockPos& pos = omen->mPosition;
    utils::shortHighligntBlock(player.getDimensionId(), pos, mce::Color::GREEN(), 80);
    return {"translate.data.info.raidOmen"_tr(player.getRealName(), pos.toString()), true};
}

void highlightBlockEntity(Player* player, int radius, int time) {
    if (player) {
        int  dimid  = player->getDimensionId();
        auto origin = player->getPosition();
        // int               range  = std::max(radius, 0);
        Vec3              offset{radius, radius, radius};
        static int        colorindex = 0;
        static std::array colors{
            mce::Color::BLACK(),
            mce::Color::BLUE(),
            // mce::Color::CYAN(),
            mce::Color::GREEN(),
            // mce::Color::GREY(),
            // mce::Color::MINECOIN_GOLD(),
            // mce::Color::ORANGE(),
            // mce::Color::PINK(),
            mce::Color::PURPLE(),
            // mce::Color::REBECCA_PURPLE(),
            mce::Color::RED(),
            mce::Color::WHITE(),
            mce::Color::YELLOW()
        };
        std::vector<::BlockActor*> blockActors{};
        player->getDimensionBlockSource().fetchBlockEntities({origin - offset, origin + offset}, blockActors, false);
        for (auto blockActor : blockActors)
            if (blockActor) utils::shortHighligntBlock(dimid, blockActor->mPosition, colors[colorindex], time);
        colorindex = (colorindex + 1) % colors.size();
    }
}

} // namespace coral_fans::functions
