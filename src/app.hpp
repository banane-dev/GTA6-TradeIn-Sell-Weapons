#pragma once
#include "inventory.hpp"
#include "book.hpp"
#include "ui.hpp"
#include "cooldown.hpp"
#include "store.hpp"
#include "wheel.hpp"
#include "map.hpp"

namespace trade {
template<class Backend=Game,class Text=StoreText>
struct Application {
    Settings cfg;
    Backend game;
    Controls input;
    WheelReader wheel;
    WheelCaption<> caption;
    bool wheelCentre{};
    Cooldown cooldown;
    ShopLabels labels;
    Book book;
    Exchange exchange;
    std::optional<Player> owner;
    std::optional<Counter> counter;
    Menu menu;
    Storefront store;
    Showcase<> showcase;
    bool preview{};
    bool counterMenu{};
    enum class Stock { empty, walletFull, handIn, sale };
    Stock stock{};
    bool canTrade() const {return stock==Stock::sale || stock==Stock::handIn;}
    MerchantAction action;
    Prompt value,entry,feedback,confirm,back,event;
    bool locations{};
    Point lastShop{},lastBranch{};
    Special nearby{};
    Focus focus;
    Quote price;
    msg::Pack translations;
    msg::Text tr;
    bool shopEnabled{},targeted{},inlineAction{},occupied{};
    U64 refreshOwner{},refreshPrice{},lastTick{},openUntil{};
    int previousClock{};
    bool start() {
        image=ptr(api.image());
        if (api.build()!=buildStamp || !gameImage(image) || !api.supports(n::required)) {
            api.log("TradeIn: unsupported Story build or missing natives. Disabled.");
            return false;
        }
        cfg=settings();
        if (!matches(promptChecks) || !api.supports(n::prompts)) {
            api.log("TradeIn: native interaction prompts unavailable. Disabled.");
            return false;
        }
        if (!matches(retailChecks)) {
            api.log("TradeIn: incompatible purchase price lookup. Disabled.");
            return false;
        }
        Retail::useLabels=matches(labelChecks) && api.available(n::itemLabel);
        locations=api.supports(n::mapping);
        shopEnabled=matches(moneyChecks) && matches(carryChecks) && matches(storeChecks) && api.supports(n::storefront);
        preview=matches(displayChecks) && api.supports(n::showcase);
        wheelCentre=cfg.wheel && Retail::useLabels && matches(displayChecks) && matches(wheelChecks) && api.available(n::notifyWheel);
        targeted=shopEnabled && api.supports(n::counterUi);
        inlineAction=targeted && matches(actionChecks) && api.supports(n::actionUi);
        const auto map=shopEnabled && locations ? MapSupport::detect() : MapSupport{};
        cooldown.markers=cfg.markers && map.clocks && api.supports(n::mapModifiers);
        labels.enabled=map.index && Retail::useLabels;
        labels.names=labels.enabled && map.names;
        labels.cards=labels.enabled && map.text!=MapCard::Provider::none;
        api.report("TradeIn: map descriptions=%d, text provider=%s, pin labels=%d, index=%d.",
            labels.cards,map.text==MapCard::Provider::none ? "unsupported" :
            map.text==MapCard::Provider::switchboard ? "Switchboard" : "game",labels.names,map.index);
        cooldown.hints=shopEnabled && matches(hintChecks);
        counterMenu=targeted && api.supports(n::actionUi);
        shopEnabled=counterMenu;
        api.report("TradeIn 1.0: wheel=%d merchant=%d target=%d inlineX=%d counterMenu=%d preview=%d clocks=%d hints=%d quota=%d/%dh.",
            cfg.wheel,shopEnabled,targeted,inlineAction,counterMenu,preview,cooldown.markers,cooldown.hints,cfg.limit,cfg.hours);
        if (!shopEnabled) api.log("TradeIn: unsupported wallet or native menu. No sales.");
        const auto& prices=cfg.pricing;
        api.report("TradeIn: base=%d%% parts=%d%% finishes=%d%% max=%d%% unit=%d legendary=%d x%.2f names=%d wheelCentre=%d mapOffers=%d bonus=%d-%d%%.",
            prices.base,prices.parts,prices.finishes,prices.maximum,prices.rounding,prices.sellLegendary,
            prices.legendaryPercent/100.,Retail::useLabels,wheelCentre,labels.cards || labels.names,prices.bonusMin,prices.bonusMax);
        if (!cooldown.markers && cfg.markers) api.log("TradeIn: shop clock unavailable. Map descriptions checked separately.");
        if (shopEnabled && !cooldown.hints) api.log("TradeIn: using interaction prompts for cooldown hints.");
        return shopEnabled || cfg.wheel;
    }
    void review() {
        exchange.stop();
        api.log("TradeIn: unresolved sale. Check the last save and the pending ledger before resuming.");
    }
    void closeList() {
        showcase.reset();
        confirm.clear();back.clear();
        store.restore();
        menu.close(input);
    }
    void leave() {
        if (exchange.busy()) review();
        caption.clear();
        value.clear();
        feedback.clear();
        event.clear();
        entry.clear();
        action.clear();
        occupied=false;
        stock=Stock::empty;
        openUntil=0;
        if (counter || store.list) {
            closeList();
            menu.message=Info::none;
            counter.reset();
        }
        focus={};price={};refreshPrice=0;
    }
    Point branch(Point here,float radius) const {
        if (lastShop.within(here,18.f) && lastBranch.valid()) return lastBranch;
        if (locations && here.valid()) {
            const auto nearest=labels.nearest(here,radius);
            if (nearest.valid()) return nearest;
            const auto group=ShopClock::find(here).group;
            if (group) {
                const auto centre=api.read<Point>(n::groupPos,group);
                if (here.within(centre,radius)) return centre;
            }
        }
        return {};
    }
    void updateWheel(const Heap& heap,int clock,U64 now) {
        auto selected=wheel.poll(heap,now,owner->ped);
        // The script's current label is also available on frames when the
        // slot object isn't resolved yet. Only accept the exact carried copy.
        if (wheel.activeUi && model(wheel.highlighted) && wheel.highlighted!=selected.model) {
            selected={};
            if (focus.model==wheel.highlighted && now<refreshPrice) selected=focus;
            else if (auto rows=equipped(*owner)) {
                for (const auto& r:*rows) if (r.hash==wheel.highlighted && bodyCheck(*owner,r.hash,r.guid)) {
                    if (selected.guid) {selected={};break;}
                    selected={r.guid,r.hash};
                }
            }
        }
        if (!selected.guid) {caption.clear();focus={};price={};value.clear();return;}
        if (focus!=selected || now>=refreshPrice) {
            const bool changed=focus!=selected;
            focus=selected;
            refreshPrice=now+200;
            price=game.wheelQuote(*owner,selected,cfg.pricing);
            if (price && price.offer.item->hash!=selected.model) price={};
            if (price && (book.history.sold(selected.guid,clock) || book.legacy.applies(selected.guid,clock)))
                price={Status::locked};
            if (price) {
                const auto here=api.read<Point>(n::position,owner->ped.a,owner->ped.b,0);
                nearby=Special::at(branch(here,18.f),clock,cfg.pricing);
                nearby.apply(price.offer,cfg.pricing);
            }
            if (changed && (cfg.debug || selected.loadout || !price))
                api.report("TradeIn: %s model %08X, status %u, value %d.",
                    selected.loadout ? "loadout" : "wheel",selected.model,static_cast<U32>(price.status),price.offer.price);
        }
        if (price && wheelCentre && (!wheel.slotName || wheel.slotName==get<U32>(wheel.activeUi+0x6c) ||
            wheel.slotName==caption.category) && caption.show(wheel.activeUi,price.offer,tr)) {
            value.clear();return;
        }
        caption.clear();
        if (price) value.show(game,wheelValue(price.offer,tr));
        else if (selected.loadout) value.clear();
        else if (price.status==Status::special) value.show(game,tr(msg::Unique));
        else if (price.status==Status::owned) value.show(game,tr(msg::CannotDrop));
        else if (price.status==Status::locked) value.show(game,tr(msg::NoSale));
        else value.clear();
    }
    Info status(U64 now) const {
        if (exchange.phase==Phase::stopped || (book.interrupted && !exchange.busy())) return Info::review;
        if (!book.ready && !exchange.busy()) return Info::unavailable;
        return now<menu.until ? menu.message : Info::none;
    }
    bool submit(const Offer& row,int clock,U64 now) {
        const auto outcome=exchange.start(game,book,*owner,*counter,row,cfg,clock,now);
        if (outcome==Outcome::review) {review();closeList();return false;}
        if (outcome==Outcome::refused) {
            menu.notify(Info::failed,now);
            menu.refresh=0;
            if (!book.ready) api.log("TradeIn: cannot reserve sale in LocalAppData. No cash or inventory change.");
            else api.report("TradeIn: refused %08X on final checks or removal. No cash requested.",row.item ? row.item->hash : 0u);
            return false;
        }
        return true;
    }
    void sell(int clock,U64 now) {
        if (exchange.busy() || !store.visible || !store.focused() ||
            store.selected!=store.selection(menu) || menu.index>=menu.items.size() ||
            store.rows!=store.lines(menu,tr,book.history.at(counter->where,clock,cfg).left,cfg.limit)) return;
        const auto& row=menu.items[menu.index];
        const auto b=game.balance(*owner);
        if (!b.purse || !row.fits(b.amount)) {
            menu.notify(Info::fullWallet,now);menu.refresh=0;menu.canAccept=false;
            return;
        }
        // Submit the selected copy on the confirming frame. The preview
        // is independent of the inventory request and never gates payment.
        if (!submit(row,clock,now)) return;
        showcase.reset();
        input.armed=false;
        openUntil=0;
        menu.items.clear();
        menu.index=0;
        menu.canAccept=false;
        menu.message=Info::none;
        menu.refresh=0;
        store.lockSelection();
        if (!store.template render<Text>(menu,tr,0,cfg.limit,now,true)) closeList();
    }
    static Stock classify(const std::vector<Offer>& offers,Balance cash) {
        if (offers.empty()) return Stock::empty;
        if (!cash.purse || cash.amount<0) return Stock::empty;
        bool handIn=false;
        for (const auto& o:offers) {
            if (o.paid) handIn=true;
            else if (o.fits(cash.amount)) return Stock::sale;
        }
        return handIn ? Stock::handIn : Stock::walletFull;
    }
    void showEntry(Availability available,U64 now) {
        const auto info=status(now);
        const bool offline=info==Info::review || info==Info::unavailable;
        const bool allow=!offline && available.left>0 && canTrade();
        std::string label=tr(msg::SellWeapons);
        if (offline) label=tr(msg::Unavailable);
        else if (!available.left) label=duration(available.wait,tr);
        occupied=false;
        if (inlineAction && counter->prompt) {
            const auto mode=action.sync(game,*counter,label,allow);
            if (mode==MerchantAction::Mode::attached) {entry.clear();return;}
            occupied=mode==MerchantAction::Mode::occupied;
        }
        if (occupied) {
            // The partner's Y/X shop must keep both of its actions.
            entry.show(game,label+"   [V]",0,allow);
        } else entry.show(game,label,n::contextX,allow);
    }
    void dealerPrompts(Availability available,U64 now) {
        const auto info=status(now);
        const auto deal=counter->special(previousClock,cfg.pricing);
        if (stock==Stock::walletFull && available.left && book.ready && info==Info::none)
            event.show(game,tr(msg::Full));
        else if (deal && stock==Stock::sale && !store.list && available.left && book.ready && info==Info::none)
            event.show(game,promotion(deal,tr));
        else event.clear();
        if (store.list) {
            entry.clear();action.clear();
            if (menu.selectable()) {
                const bool handIn=menu.items[menu.index].paid;
                confirm.show(game,tr(handIn ? msg::HandIn : msg::Sell),n::accept);
            }
            else confirm.clear();
            if (exchange.busy()) back.clear();
            else back.show(game,tr(msg::Back),n::cancel);
        } else showEntry(available,now);
        switch (info) {
        case Info::complete:
            if (menu.earned) feedback.show(game,tr.format(msg::Sold,{{"price",dollars(menu.earned,tr)}}));
            else feedback.show(game,tr(msg::Paid));
            break;
        case Info::fullWallet:
            feedback.show(game,tr(msg::Full));break;
        case Info::failed:
            feedback.show(game,tr(msg::Cancelled));break;
        case Info::review:
            feedback.show(game,tr(msg::Unresolved));break;
        default:feedback.clear();break;
        }
    }
    void updateShop(Counter current,int clock,U64 now) {
        if (!counter || !counter->same(current)) {
            const U64 pending=counter ? 0 : openUntil;
            leave();
            openUntil=pending;
            counter=current;
            const auto centre=branch(counter->where,40.f);
            counter->branch=centre.valid() ? centre : counter->where;
            lastShop=counter->where;
            lastBranch=counter->branch;
            cooldown.next=0;
            api.report("TradeIn: counter %08X, interaction %d, browse %d, ledger ready=%d.",
                       counter->kind,counter->prompt,counter->browse,book.ready);
        }
        const auto available=book.history.at(counter->where,clock,cfg);
        if (!exchange.busy()) {
            const bool trading=available.left && book.ready && !book.interrupted && exchange.phase==Phase::idle;
            if (!trading) {
                stock=Stock::empty;
                menu.refresh=0;
                if (menu.open) closeList();
            } else if (menu.open && input.pressed.back) {
                closeList();
            }
            // Check the actual dealer inventory on approach, then periodically.
            // Every open request must pass a fresh check before opening the
            // native list or taking control of the camera, including buffered X.
            const bool request=trading && !menu.open && !input.draining && input.armed &&
                !input.down.accept && !input.down.back && !input.down.buy &&
                (input.pressed.open || (openUntil && now<=openUntil) || entry.pressed());
            openUntil=0;
            const auto deal=counter->special(clock,cfg.pricing);
            if (trading && (request || now>=menu.refresh || deal!=store.deal)) {
                if (store.deal!=deal) menu.canAccept=false;
                store.deal=deal;
                auto offers=game.list(*owner,request || (cfg.debug && !menu.refresh),cfg.pricing);
                std::erase_if(offers,[&](const Offer& o){return book.history.sold(o.guid,clock);});
                for (auto& offer:offers) {
                    deal.apply(offer,cfg.pricing);
                    offer.paid=book.legacy.applies(offer.guid,clock);
                    if (request && book.legacy.guid==offer.guid)
                        api.report("TradeIn: legacy copy, game time=%d, receipt=%d, hand-in=%d.",
                                   clock,book.legacy.when,offer.paid);
                }
                const auto cash=game.balance(*owner);
                stock=classify(offers,cash);
                menu.refresh=now+300;
                if (request && canTrade()) {
                    showEntry(available,now);
                    if (!occupied || (input.pressed.open && keys['V'])) {
                        if (counterMenu && store.request(*counter)) {
                            action.clear();entry.clear();
                            menu.open=true;menu.canAccept=false;
                        } else {
                            api.log("TradeIn: merchant busy, no list opened.");
                            menu.notify(Info::failed,now);
                        }
                    }
                }
                if (menu.open) {
                    // The quota limits completed sales, never the number of choices.
                    menu.replace(std::move(offers),cash.purse ? cash.amount : -1);
                    if (menu.items.empty()) closeList();
                }
            }
            if (menu.open && store.list) {
                menu.navigate(input);
                if (!store.template render<Text>(menu,tr,available.left,cfg.limit,now)) {
                    api.log("TradeIn: counterMenu fields changed. Sale cancelled.");
                    leave();return;
                }
                if (!store.visible) showcase.reset();
                if (preview && store.visible) {
                    const auto selected=menu.selectable() ? menu.items[menu.index].item->hash : 0u;
                    showcase.update(selected,now,store.rows.size());
                }
                if (menu.accept(input,store.visible && store.focused())) sell(clock,now);
            }
        }
        if (!counter->prompt && !menu.open && counterMenu) {leave();return;}
        dealerPrompts(available,now);
    }
    DWORD tick(U64 now,bool foreground=true) {
        if (showcase.job.handle) showcase.collect();
        const bool suspended=paused();
        const bool active=api.inView() && !suspended;
        if (menu.open && now-lastTick>250) input.armed=false;
        input.update(active && foreground);
        const bool focused=store.focused();
        if (focused) store.previousRows.clear();
        const bool pending=!focused && store.updating(now);
        if (focused || pending) store.protect(!suspended);
        if ((!active || !foreground) && (store.list || exchange.busy())) {
            menu.canAccept=false;openUntil=0;
            if (store.list && !focused && !pending) closeList();
            if (active && focused && store.visible && showcase.ready && !exchange.busy())
                showcase.update(showcase.wanted,now,store.rows.size());
            if (exchange.busy()) exchange.since+=now-lastTick;
            lastTick=now;
            return 0;
        }
        lastTick=now;
        if (!active) {leave();cooldown.fallback.clear();return 80;}
        const auto ped=api.read<Entity>(n::ped);
        if (!playable(ped)) {
            leave();
            cooldown.fallback.clear();
            cooldown.next=0;
            owner.reset();wheel={};game.shops={};refreshOwner=0;
            return 160;
        }
        const int clock=api.read<int>(n::epoch);
        if (clock<=0) {leave();return 160;}
        // Once the player submits a sale, loss of the dealer prompt must
        // not interrupt settlement for this same player and wallet.
        if (exchange.busy()) {
            if (focused || pending) store.lockSelection();
            if (input.pressed.back || (!focused && !pending)) closeList();
            if (exchange.phase==Phase::removing) game.observeRemoval(exchange.player);
            const auto previous=exchange.phase;
            const auto outcome=exchange.step(game,book,clock,now);
            if (previous==Phase::removing && exchange.phase==Phase::paying)
                api.report("TradeIn: removal verified %08X, retained=%d. Awaiting $%d.",
                           exchange.item.item->hash,exchange.retained,exchange.item.price);
            if (outcome==Outcome::review)
                api.report("TradeIn: verification failed %08X during %s, request seen=%d state=%u locker=%s.",
                           exchange.item.item->hash,previous==Phase::removing ? "removal" : "payment",
                           game.requestSeen,game.lastState,game.lockerStatus);
            if (outcome==Outcome::waiting) {
                // A slow inventory update must not hold the camera or the
                // counter UI. The reservation still blocks any second sale.
                if (menu.open && now-exchange.since>=500) closeList();
                return 0;
            }
            if (outcome==Outcome::review) {review();closeList();}
            if (outcome==Outcome::refused) {
                closeList();
                menu.notify(Info::failed,now);
                api.log("TradeIn: game kept the selected weapon. No payout requested.");
            }
            if (outcome==Outcome::sold) {
                menu.earned=exchange.item.paid ? 0 : exchange.item.price;
                menu.notify(Info::complete,now);
                menu.refresh=0;refreshPrice=0;cooldown.next=0;labels.refresh=0;
                api.report("TradeIn: verified sale %08X for $%d.",exchange.item.item->hash,menu.earned);
            }
        }
        const auto heap=Heap::current();
        const auto current=shopEnabled ? game.shops.poll(heap,ped,now,targeted,input.leftTrigger,
            (menu.open || exchange.busy()) && counter ? &*counter : nullptr) : std::nullopt;
        if (!input.leftTrigger || !foreground) openUntil=0;
        else if (!counter && !current && input.pressed.open && (game.shops.cursor || game.shops.links) &&
                 !activeShop(ped)) openUntil=now+240;
        if (owner && (owner->ped!=ped || clock<previousClock)) {
            leave();owner.reset();wheel={};refreshOwner=0;
            cooldown.next=0;
        }
        if (clock/3600!=previousClock/3600) refreshPrice=0;
        previousClock=clock;
        if (now>=refreshOwner || (current && !counter)) {
            refreshOwner=now+500;
            const auto who=identify(ped);
            if (owner!=who) {
                leave();owner=who;
                if (owner && book.root!=owner->root) {
                    if (shopEnabled) game.list(*owner,true,cfg.pricing);
                    cooldown.resetVisit();
                    book.open(owner->root,clock);
                    if (!book.ready) api.log("TradeIn: ledger is incomplete or unreadable. Sales disabled.");
                }
            }
            const auto language=api.read(n::language);
            tr=translations.select(cfg.language,language);
            if (labels.languageChanged(language)) {
                refreshPrice=0;
                if (labels.enabled) api.report("TradeIn: refreshing map offers, language=%s.",translations.code.c_str());
            }
        }
        if (!owner) {
            cooldown.resetVisit();
            cooldown.syncMap({},game,cfg.debug);
            return 100;
        }
        labels.tick(now,clock,book,cfg,tr);
        if (current && foreground) updateShop(*current,clock,now);
        else {
            if (counter || exchange.busy()) leave();
            if (cfg.wheel && foreground) updateWheel(heap,clock,now);
            else {caption.clear();value.clear();}
            if (exchange.phase==Phase::stopped)
                feedback.show(game,tr(msg::Unresolved));
        }
        if (shopEnabled) cooldown.sync(book.history,clock,cfg,tr,now,game,ped,foreground);
        return 0;
    }
};
} // namespace trade
