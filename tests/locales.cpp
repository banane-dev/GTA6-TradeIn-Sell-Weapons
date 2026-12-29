// Exercise the installed TradeIn layout with the same text builders as the ASI.
#include "app.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace {
using namespace trade;
using SV = std::string_view;
namespace fs = std::filesystem;
constexpr SV codes[] = {"en","de","es","fr","it","pt","ru","zh","zh-tw","ja","ko","pl","tr","id","hi","bn","ar","ur"};
int fields{}, rows{};
#define REQUIRE(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"Locale test failed at line %d: %s\n",__LINE__,#condition); \
    std::exit(1); } } while (false)

void checkText(const std::string& value) {
    REQUIRE(!value.empty() && value.size()<256 && value.find_first_of("~<>{}\n\r\t")==SV::npos);
    REQUIRE(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.c_str(),-1,nullptr,0)>0);
}

void shop(msg::Text tr) {
    for (int wait:{1,60,3599,3600,3900,259199}) {
        auto time=remainingTime(wait,tr);
        auto description=tr.format(msg::PausedBody,{{"time",time}});
        checkText(description);
        REQUIRE(description.find(time)!=SV::npos);
        checkText(tr.format(msg::ShopOpen,{{"wait",duration(wait,tr)}}));
    }
    for (int family:{0,1,2,3,4,5,6,7,8,9,11,12}) {
        auto promo=promotion({family,50},tr);
        checkText(promo);
        REQUIRE(promo.find("50")!=SV::npos);
    }
    for (const auto& model:models) {
        Storefront store{};
        store.deal={model.family,50};
        Menu menu{};
        Offer offer{};
        offer.item=&model;
        offer.price=12500;
        offer.retail=16000;
        offer.bonus=50;
        const auto caption=wheelValue(offer,tr);
        const auto price=dollars(offer.price,tr);
        checkText(caption);
        REQUIRE(caption.find(price)!=SV::npos && caption.find("50")!=SV::npos);
        for (bool paid:{false,true}) {
            offer.paid=paid;
            menu.items={offer};
            auto list=store.lines(menu,tr,2,2);
            REQUIRE(list.size()==3 && list.back().enabled && list[1].description==promotion(store.deal,tr));
            for (const auto& entry:list) checkText(entry.description);
            REQUIRE(list.back().description.find(Retail::name(model,tr))!=SV::npos);
            REQUIRE((list.back().description.find(price)==SV::npos)==paid);
            ++rows;
        }
    }
}

void customLanguage() {
    const auto root=fs::absolute("build/test/custom-language");
    const auto dir=root/"Localization"/"TradeIn";
    fs::create_directories(dir);
    const auto ini=root/"TradeIn.ini";
    std::ofstream(ini)<<"[TradeIn]\nLanguage=NL_bE\n";
    std::ofstream(dir/"nl.ini",std::ios::binary)<<"\xef\xbb\xbf[Text]\r\nSellWeapons=Verkopen\r\n"
        "WheelValue=Waarde {price}\r\nRow={price}\r\nWait={time}{time}\r\nFull=~r~markup\r\n"
        "Sold=bad\xff {price}\r\nNoSale="<<std::string(192,'a')<<"\r\n";
    std::ofstream(dir/"nl-be.ini")<<"[Text]\nSellWeapons=Wapens verkopen\n";
    auto cfg=readSettings(ini.c_str()).language;
    REQUIRE(cfg.code=="nl-be");
    msg::Pack pack;
    auto view=pack.select(cfg,l10n::languageId("de"));
    REQUIRE(SV(view(msg::SellWeapons))=="Wapens verkopen");
    REQUIRE(view.format(msg::WheelValue,{{"price","$110"}})=="Waarde $110");
    for (auto k:{msg::Row,msg::Wait,msg::Full,msg::Sold,msg::NoSale})
        REQUIRE(SV(view(k))==msg::entries[k].en);
    cfg.folder.clear();
    cfg.code="zz-missing";
    REQUIRE(SV(pack.select(cfg,0)(msg::SellWeapons))=="Sell weapons");
    cfg.code.clear();
    REQUIRE(SV(pack.select(cfg,l10n::languageId("de-de"))(msg::SellWeapons))=="Waffen verkaufen");
    REQUIRE(SV(pack.select(cfg,l10n::languageId("fr"))(msg::SellWeapons))=="Sell weapons");
    REQUIRE(l10n::normalize(L"../../foo")=="en" && l10n::normalize(L"Auto").empty());
}
}

int main() {
    const auto ini=fs::absolute("dist/mods/TradeIn.ini");
    REQUIRE(fs::is_regular_file(ini));
    auto cfg=readSettings(ini.c_str());
    const auto& p=cfg.pricing;
    REQUIRE(cfg.limit==2 && cfg.hours==24 && cfg.wheel && cfg.markers && !cfg.debug);
    REQUIRE(!p.sellLegendary && p.legendaryPercent==300 && p.base==35 && p.parts==15 && p.finishes==7);
    REQUIRE(p.maximum==85 && p.rounding==5 && p.bonusHours==24 && p.bonusChance==100);
    REQUIRE(p.bonusMin==15 && p.bonusMax==50 && p.bonusStep==5 && cfg.language.code.empty());
    msg::Pack pack;
    for (auto tag:codes) {
        cfg.language.code=tag;
        auto view=pack.select(cfg.language,l10n::languageId("de"));
        REQUIRE(pack.code==tag);
        REQUIRE(pack.accepted==pack.strings.size()*(tag=="zh-tw" ? 2 : 1));
        for (size_t i=0;i<pack.strings.size();++i) {
            REQUIRE(!pack.strings[i].empty() && view(i)==pack.strings[i]);
            ++fields;
        }
        shop(view);
        cfg.language.code.clear();
        msg::Pack automatic;
        automatic.select(cfg.language,l10n::languageId(tag));
        REQUIRE(automatic.code==tag && automatic.strings==pack.strings);
    }
    customLanguage();
    std::printf("PASS: %d translated fields, %d shop rows, language detection, regional overrides and fallbacks.\n",fields,rows);
}
