#include "bookmgmt/Catalog.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>

#include "bookmgmt/Exceptions.h"
#include "bookmgmt/Book.h"
#include "bookmgmt/MT26063_EBook.h"
#include "bookmgmt/MT26063_Journal.h"

namespace bookmgmt {

namespace {
std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
}
}  // namespace

Resource& Catalog::add(std::unique_ptr<Resource> r) {
    if (!r) throw std::invalid_argument("cannot add a null resource");
    const std::string id = r->id();
    if (items_.count(id)) throw DuplicateIdError(id);
    Entry& e = items_[id];
    e.resource = std::move(r);
    return *e.resource;
}

bool Catalog::contains(const std::string& id) const { return items_.count(id) > 0; }

Resource* Catalog::find(const std::string& id) {
    auto it = items_.find(id);
    return it == items_.end() ? nullptr : it->second.resource.get();
}

const Resource* Catalog::find(const std::string& id) const {
    auto it = items_.find(id);
    return it == items_.end() ? nullptr : it->second.resource.get();
}

Resource& Catalog::get(const std::string& id) {
    if (Resource* r = find(id)) return *r;
    throw NotFoundError(id);
}

const Resource& Catalog::get(const std::string& id) const {
    if (const Resource* r = find(id)) return *r;
    throw NotFoundError(id);
}

void Catalog::remove(const std::string& id) {
    if (items_.erase(id) == 0) throw NotFoundError(id);
}

int Catalog::holdings(const std::string& id) const {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    return it->second.holdings;
}

void Catalog::addHoldings(const std::string& id, int units) {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (it->second.holdings + units < 0)
        throw std::invalid_argument("holdings cannot become negative");
    it->second.holdings += units;
}


namespace {
void validatePatronId(const std::string& patronId) {
    if (patronId.empty())
        throw std::invalid_argument("patron ID must not be empty");
}
}  // namespace

void Catalog::borrowCopy(const std::string& id, const std::string& patronId) {
    validatePatronId(patronId);
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (dynamic_cast<const ElectronicResource*>(it->second.resource.get()))
        throw std::invalid_argument("electronic resources use sessions, not print borrowing");
    Entry& entry = it->second;
    if (entry.borrowers.count(patronId))
        throw std::invalid_argument("patron already has a copy of this resource");
    if (static_cast<int>(entry.borrowers.size()) >= entry.holdings)
        throw std::invalid_argument("no available print copies");
    entry.borrowers.insert(patronId);
}

void Catalog::returnCopy(const std::string& id, const std::string& patronId) {
    validatePatronId(patronId);
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (dynamic_cast<const ElectronicResource*>(it->second.resource.get()))
        throw std::invalid_argument("electronic resources use sessions, not print returns");
    if (it->second.borrowers.erase(patronId) == 0)
        throw std::invalid_argument("patron has no borrowed copy of this resource");
}

void Catalog::openSession(const std::string& id, const std::string& patronId) {
    validatePatronId(patronId);
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (!dynamic_cast<const ElectronicResource*>(it->second.resource.get()))
        throw std::invalid_argument("print resources do not support electronic sessions");
    Entry& entry = it->second;
    if (entry.sessionPatrons.count(patronId))
        throw std::invalid_argument("patron already has an active session");
    if (static_cast<int>(entry.sessionPatrons.size()) >= entry.holdings)
        throw std::invalid_argument("no licensed seats available");
    entry.sessionPatrons.insert(patronId);
}

void Catalog::closeSession(const std::string& id, const std::string& patronId) {
    validatePatronId(patronId);
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (!dynamic_cast<const ElectronicResource*>(it->second.resource.get()))
        throw std::invalid_argument("print resources do not support electronic sessions");
    if (it->second.sessionPatrons.erase(patronId) == 0)
        throw std::invalid_argument("patron has no active session for this resource");
}

int Catalog::borrowedCopies(const std::string& id) const {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    return static_cast<int>(it->second.borrowers.size());
}

int Catalog::activeSessions(const std::string& id) const {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    return static_cast<int>(it->second.sessionPatrons.size());
}

int Catalog::availableCopies(const std::string& id) const {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (dynamic_cast<const ElectronicResource*>(it->second.resource.get()))
        throw std::invalid_argument("electronic resources have licensed seats, not print copies");
    return it->second.holdings - static_cast<int>(it->second.borrowers.size());
}

int Catalog::availableSeats(const std::string& id) const {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    if (!dynamic_cast<const ElectronicResource*>(it->second.resource.get()))
        throw std::invalid_argument("print resources do not have licensed seats");
    return it->second.holdings - static_cast<int>(it->second.sessionPatrons.size());
}

std::vector<const Resource*> Catalog::where(
    const std::function<bool(const Resource&)>& pred) const {
    std::vector<const Resource*> out;
    for (const auto& [id, entry] : items_)
        if (pred(*entry.resource)) out.push_back(entry.resource.get());
    return out;
}

std::vector<const Resource*> Catalog::all() const {
    return where([](const Resource&) { return true; });
}

std::vector<const Resource*> Catalog::byCategory(ResourceCategory c) const {
    return where([c](const Resource& r) { return r.category() == c; });
}

std::vector<const Resource*> Catalog::searchTitle(const std::string& text) const {
    const std::string needle = lower(text);
    return where([&needle](const Resource& r) {
        return lower(r.title()).find(needle) != std::string::npos;
    });
}

std::vector<const Resource*> Catalog::searchAuthor(const std::string& text) const {
    const std::string needle = lower(text);
    if (needle.empty()) return {};

    return where([&needle](const Resource& r) {
        const auto matchesAuthor = [&needle](const std::vector<std::string>& authors) {
            for (const auto& author : authors) {
                if (lower(author).find(needle) != std::string::npos) return true;
            }
            return false;
        };

        if (const auto* book = dynamic_cast<const Book*>(&r))
            return matchesAuthor(book->authors());
        if (const auto* ebook = dynamic_cast<const EBook*>(&r))
            return matchesAuthor(ebook->authors());
        return false;
    });
}

std::vector<const Resource*> Catalog::searchIdentifier(
    const std::string& identifier) const {
    if (identifier.empty()) return {};

    return where([&identifier](const Resource& r) {
        if (const auto* book = dynamic_cast<const Book*>(&r))
            return book->isbn() == identifier;
        if (const auto* ebook = dynamic_cast<const EBook*>(&r))
            return ebook->isbn() == identifier;
        if (const auto* journal = dynamic_cast<const Journal*>(&r))
            return journal->issn() == identifier;
        return false;
    });
}

std::vector<const Resource*> Catalog::searchYearRange(
    int firstYear, int lastYear) const {
    if (firstYear > lastYear)
        throw std::invalid_argument("first publication year must not exceed last year");

    return where([firstYear, lastYear](const Resource& r) {
        return r.year() >= firstYear && r.year() <= lastYear;
    });
}

}  // namespace bookmgmt
