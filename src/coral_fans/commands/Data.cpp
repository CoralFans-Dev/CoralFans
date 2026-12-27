#include "coral_fans/functions/data/Data.h"
#include "coral_fans/Config.h"
#include "coral_fans/base/Macros.h"
#include "coral_fans/base/Utils.h"


#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"
#include "ll/api/command/runtime/ParamKind.h"
#include "ll/api/command/runtime/RuntimeOverload.h"
#include "ll/api/i18n/I18n.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/BlockSource.h"
#include "mc/world/phys/HitResult.h"


#include <string>
#include <string_view>

namespace coral_fans::commands {

static Actor*
getSingleTarget(CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
    using ll::i18n_literals::operator""_tr;
    const auto actors = self["target"].get<ll::command::ParamKind::Actor>().results(origin);
    if (actors.size() == 1) return *actors.begin();
    output.error(actors.empty() ? "command.data.error"_tr() : "command.data.tooManyTargets"_tr());
    return nullptr;
}

void registerDataCommand(config::CommandConfigStruct& config) {
    if (!config.enabled) return;
    using ll::i18n_literals::operator""_tr;

    // reg cmd
    auto& dataCommand = ll::command::CommandRegistrar::getInstance(false)
                            .getOrCreateCommand(config.command, "command.data.description"_tr(), config.permission);

    // block [blockPos: x y z]
    dataCommand.runtimeOverload()
        .text("block")
        .optional("blockPos", ll::command::ParamKind::BlockPos)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            BlockPos blockPos;
            if (self["blockPos"].has_value())
                blockPos = self["blockPos"].get<ll::command::ParamKind::BlockPos>().getBlockPos(
                    static_cast<int>(CurrentCmdVersion::Latest),
                    origin,
                    {0, 0, 0}
                );

            else {
                const auto& hitrst = player->traceRay(5.25f, false, true);
                if (!hitrst) return output.error("command.data.error"_tr());
                blockPos = hitrst.mBlock;
            }
            utils::segmentAndSendToPlayer(functions::getBlockData(player->getDimensionBlockSource(), blockPos), player);
        });

    // block nbt [path]
    dataCommand.runtimeOverload()
        .text("block")
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            const auto& hitrst = player->traceRay(5.25f, false, true);
            if (!hitrst) return output.error("command.data.error"_tr());
            BlockPos    blockPos = hitrst.mBlock;
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            auto rst = functions::getBlockNbt(0, player->getDimensionBlockSource(), blockPos, path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // blockentity nbt [path]
    dataCommand.runtimeOverload()
        .text("blockentity")
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            const auto& hitrst = player->traceRay(5.25f, false, true);
            if (!hitrst) return output.error("command.data.error"_tr());
            BlockPos    blockPos = hitrst.mBlock;
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            auto rst = functions::getBlockNbt(1, player->getDimensionBlockSource(), blockPos, path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // block <blockPos: x y z> nbt [path]
    dataCommand.runtimeOverload()
        .text("block")
        .required("blockPos", ll::command::ParamKind::BlockPos)
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            BlockPos blockPos = self["blockPos"].get<ll::command::ParamKind::BlockPos>().getBlockPos(
                static_cast<int>(CurrentCmdVersion::Latest),
                origin,
                {0, 0, 0}
            );
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            auto rst = functions::getBlockNbt(0, player->getDimensionBlockSource(), blockPos, path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // blockentity <blockPos: x y z> nbt [path]
    dataCommand.runtimeOverload()
        .text("blockentity")
        .required("blockPos", ll::command::ParamKind::BlockPos)
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            BlockPos blockPos = self["blockPos"].get<ll::command::ParamKind::BlockPos>().getBlockPos(
                static_cast<int>(CurrentCmdVersion::Latest),
                origin,
                {0, 0, 0}
            );
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            auto rst = functions::getBlockNbt(1, player->getDimensionBlockSource(), blockPos, path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // blockentity highlight [radius: int] [time: int]
    dataCommand.runtimeOverload()
        .text("blockentity")
        .text("highlight")
        .optional("radius", ll::command::ParamKind::Int)
        .optional("time", ll::command::ParamKind::Int)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            int radius = 16;
            if (self["radius"].has_value()) radius = self["radius"].get<ll::command::ParamKind::Int>();
            int time = 20;
            if (self["time"].has_value()) time = self["time"].get<ll::command::ParamKind::Int>();
            functions::highlightBlockEntity(player, radius, time);
        });

    // entity [target]
    dataCommand.runtimeOverload()
        .text("entity")
        .optional("target", ll::command::ParamKind::Actor)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            Actor* target;
            if (self["target"].has_value()) {
                target = getSingleTarget(origin, output, self);
                if (!target) return;
            } else {
                const auto& hitrst = player->traceRay(5.25f, true, false);
                if (!hitrst) return output.error("command.data.error"_tr());
                target = hitrst.getEntity();
            }
            auto rst = functions::getEntityData(target);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // entity nbt [path]
    dataCommand.runtimeOverload()
        .text("entity")
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            const auto& hitrst = player->traceRay(5.25f, true, false);
            if (!hitrst) return output.error("command.data.error"_tr());
            auto rst = functions::getEntityNbt(hitrst.getEntity(), path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // entity <target> nbt [path]
    dataCommand.runtimeOverload()
        .text("entity")
        .required("target", ll::command::ParamKind::Actor)
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            auto* target = getSingleTarget(origin, output, self);
            if (!target) return;
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            auto rst = functions::getEntityNbt(target, path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // redstone <chunk|signal|info> [blockPos] or redstone conn [from|to] [blockPos]
    using functions::ConnectionView;
    auto redstoneHandler = [](bool conn, ConnectionView view = ConnectionView::Both) {
        return [conn, view](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            BlockPos blockPos;
            if (self["blockPos"].has_value())
                blockPos = self["blockPos"].get<ll::command::ParamKind::BlockPos>().getBlockPos(
                    static_cast<int>(CurrentCmdVersion::Latest),
                    origin,
                    {0, 0, 0}
                );
            else {
                const auto& hitrst = player->traceRay(5.25f, false, true);
                if (!hitrst) return output.error("command.data.error"_tr());
                blockPos = hitrst.mBlock;
            }
            auto rst = functions::showRedstoneComponentsInfo(
                player->getDimension(),
                blockPos,
                conn ? 3 : self["redstoneType"].get<ll::command::ParamKind::Enum>().index,
                view
            );
            if (rst.second) {
                if (!rst.first.empty()) utils::segmentAndSendToPlayer(rst.first, player);
            } else output.error(rst.first);
        };
    };
    ll::command::CommandRegistrar::getInstance(false).tryRegisterRuntimeEnum(
        "redstoneType", {{"chunk", 0}, {"signal", 1}, {"info", 2}}
    );
    dataCommand.runtimeOverload()
        .text("redstone")
        .required("redstoneType", ll::command::ParamKind::Enum, "redstoneType")
        .optional("blockPos", ll::command::ParamKind::BlockPos)
        .execute(redstoneHandler(false));

    auto registerConn = [&](std::string_view direction, ConnectionView view) {
        auto  overload = dataCommand.runtimeOverload();
        auto& conn     = overload.text("redstone").text("conn");
        auto& command  = direction.empty() ? conn : conn.text(direction);
        command.optional("blockPos", ll::command::ParamKind::BlockPos).execute(redstoneHandler(true, view));
    };
    registerConn("", ConnectionView::Both);
    registerConn("from", ConnectionView::From);
    registerConn("to", ConnectionView::To);

    // item nbt [path]
    dataCommand.runtimeOverload()
        .text("item")
        .text("nbt")
        .optional("path", ll::command::ParamKind::String)
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            COMMAND_CHECK_PLAYER
            std::string path;
            if (self["path"].has_value()) path = self["path"].get<ll::command::ParamKind::String>();
            auto rst = functions::getItemNbt(player->getSelectedItem(), path);
            if (rst.second) utils::segmentAndSendToPlayer(rst.first, player);
            else output.error(rst.first);
        });

    // player <player: Player> uuid
    dataCommand.runtimeOverload()
        .text("player")
        .required("player", ll::command::ParamKind::Actor)
        .text("uuid")
        .execute([](CommandOrigin const& origin, CommandOutput&, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            const auto actors = self["player"].get<ll::command::ParamKind::Actor>().results(origin);
            for (const auto& i : actors) {
                if (i && i->isType(ActorType::Player)) {
                    Player* pl = static_cast<Player*>(i);
                    utils::segmentAndSendToPlayer(
                        std::format("{} = {}", pl->getRealName(), pl->getUuid().asString()),
                        pl
                    );
                }
            }
        });

    // player <target> raidomen
    dataCommand.runtimeOverload()
        .text("player")
        .required("target", ll::command::ParamKind::Player)
        .text("raidomen")
        .execute([](CommandOrigin const& origin, CommandOutput& output, ll::command::RuntimeCommand const& self) {
            using ll::i18n_literals::operator""_tr;
            const auto players = self["target"].get<ll::command::ParamKind::Player>().results(origin);
            if (players.empty()) return output.error("command.data.error"_tr());
            if (players.size() > 1) return output.error("command.data.tooManyPlayers"_tr());
            auto [message, success] = functions::highlightRaidOmen(**players.begin());
            if (success) output.success(message);
            else output.error(message);
        });
}

} // namespace coral_fans::commands
