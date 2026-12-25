#include "collection.hpp"

#include <string_view>
#include <utility>

namespace veyron {

using vise::game::joaat32;
using vise::game::NativeInvoker;
using namespace vise::natives;

static constexpr std::uint32_t no_collection = 0xFFFFFFFF;

static constexpr std::uint32_t body_tags[] = {
    joaat32("head"), joaat32("heads"), joaat32("skin"), joaat32("eyes"), joaat32("eyecaps"), joaat32("eyelashes"),
    joaat32("eyebrows"), joaat32("teeth"), joaat32("hair"), joaat32("hairstyles"), joaat32("hairstrands"),
    joaat32("beard"), joaat32("stubble"), joaat32("makeup"), joaat32("tattoos"), joaat32("fingernails"),
    joaat32("basetops"), joaat32("basebottoms"), joaat32("bodyuppers"), joaat32("bodylowers")
};

static constexpr std::uint32_t clothing_tags[] = {
    joaat32("tops"), joaat32("tshirts"), joaat32("tanktops"), joaat32("shirts"), joaat32("sweatshirts"),
    joaat32("hoodies"), joaat32("jackets"), joaat32("coats"), joaat32("vests"), joaat32("bras"), joaat32("bikini"),
    joaat32("bottoms"), joaat32("pants"), joaat32("shorts"), joaat32("skirts"), joaat32("dress"), joaat32("undies"),
    joaat32("swimsuit"), joaat32("outfits"), joaat32("shoes"), joaat32("footwear"), joaat32("boots"), joaat32("socks"),
    joaat32("gloves"), joaat32("hats"), joaat32("masks"), joaat32("shades"), joaat32("glasses"), joaat32("eyewear"),
    joaat32("headphones"), joaat32("backpacks"), joaat32("accessories"), joaat32("jewelry"), joaat32("necklaces"),
    joaat32("bracelets"), joaat32("watches"), joaat32("rings"), joaat32("piercings")
};

static bool find(vise::Host host, std::string_view name, std::uint64_t& hash) noexcept
{
    std::uint64_t found = 0;
    if (!hash && host.resolve_native_name(name, &found) == VISE_OK)
        hash = found;
    return hash != 0;
}

bool OutfitNatives::resolve(vise::Host host) noexcept
{
    return find(host, "VISE::_LOAD_OUTFIT_COLLECTION", load) &&
           find(host, "VISE::_GET_OUTFIT_COLLECTION_ITEM", item);
}

Collection::Collection(NativeInvoker invoker) noexcept
    : game(invoker),
      handle(game.try_call<std::uint32_t>(MISC::_REQUEST_OUTFIT_COLLECTION).value_or(no_collection))
{
}

Collection::~Collection()
{
    release(game, handle);
}

std::uint32_t Collection::keep() noexcept
{
    return std::exchange(handle, no_collection);
}

void Collection::release(NativeInvoker game, std::uint32_t& id) noexcept
{
    if (live(id))
        game.invoke_void(MISC::_RELEASE_OUTFIT_COLLECTION, id);
    id = no_collection;
}

bool Collection::copy(vise::NativeHandle ped) noexcept
{
    return live(handle) && game.call<bool>(MISC::_COPY_PED_OUTFIT_TO_COLLECTION, ped, handle);
}

bool Collection::insert(Piece piece) noexcept
{
    return live(handle) && game.call<bool>(MISC::_INSERT_OUTFIT_COLLECTION_ITEM, handle,
                                           std::uint64_t{piece.variant} << 32 | piece.item);
}

void Collection::strip(std::span<const std::uint32_t> tags) noexcept
{
    if (!live(handle))
        return;
    for (const auto tag : tags) {
        std::size_t removed = 0;
        while (removed < Pieces::capacity && game.call<bool>(MISC::_REMOVE_OUTFIT_COLLECTION_ITEMS_WITH_TAG, handle, tag))
            ++removed;
    }
}

std::optional<Pieces> Collection::pieces(const OutfitNatives& natives) const noexcept
{
    Pieces found;
    if (!live(handle))
        return std::nullopt;
    for (std::int32_t index = 0; index <= static_cast<std::int32_t>(Pieces::capacity); ++index) {
        const auto item = game.try_call<std::uint64_t>(natives.item, handle, index);
        if (!item)
            return std::nullopt;
        if (!*item)
            return found;
        found.add({static_cast<std::uint32_t>(*item), static_cast<std::uint32_t>(*item >> 32)});
    }
    return std::nullopt;
}

std::optional<Look> read_look(NativeInvoker game, const OutfitNatives& natives, vise::NativeHandle ped) noexcept
{
    Collection copy(game);
    if (!copy.copy(ped))
        return std::nullopt;
    const auto everything = copy.pieces(natives);
    copy.strip(body_tags);
    const auto clothes = copy.pieces(natives);
    copy.strip(clothing_tags);
    const auto unplaced = copy.pieces(natives);
    if (!everything || !clothes || !unplaced)
        return std::nullopt;

    Look look{{}, *clothes, *unplaced};
    for (const auto piece : everything->view()) {
        if (!clothes->has(piece.item))
            look.body.add(piece);
    }
    return look.body.count ? std::optional(look) : std::nullopt;
}

bool pack(Collection& target, const OutfitNatives& natives, const Pieces& body, const Pieces& clothes,
          Pieces& refused) noexcept
{
    for (const auto piece : clothes.view()) {
        if (!target.insert(piece))
            refused.add(piece);
    }
    target.strip(body_tags);
    for (const auto piece : body.view())
        target.insert(piece);

    const auto packed = target.pieces(natives);
    if (!packed)
        return false;
    const auto inside = [&](Piece piece) { return packed->has(piece.item); };
    const auto person = body.view();
    const auto wanted = clothes.view();
    return std::all_of(person.begin(), person.end(), inside) &&
           (wanted.empty() || std::any_of(wanted.begin(), wanted.end(), inside));
}

}
