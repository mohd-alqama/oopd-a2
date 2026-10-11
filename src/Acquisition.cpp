#include "bookmgmt/Acquisition.h"

#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

#include "bookmgmt/Exceptions.h"

namespace bookmgmt {

AcquisitionManager::AcquisitionManager(Catalog& catalog, Budget& budget)
    : catalog_(catalog), budget_(budget) {
    departmentBudgets_.emplace("General", &budget_);
}

void AcquisitionManager::addDepartment(const std::string& name,
                                       Budget& budget) {
    if (name.empty()) {
        throw std::invalid_argument("department name must not be empty");
    }
    if (departmentBudgets_.count(name) != 0) {
        throw std::invalid_argument("department already registered: " + name);
    }
    departmentBudgets_.emplace(name, &budget);
}

Budget& AcquisitionManager::budgetFor(const std::string& department) {
    const auto it = departmentBudgets_.find(department);
    if (it == departmentBudgets_.end()) {
        throw std::invalid_argument("unknown department: " + department);
    }
    return *it->second;
}

const Budget& AcquisitionManager::budgetFor(
    const std::string& department) const {
    const auto it = departmentBudgets_.find(department);
    if (it == departmentBudgets_.end()) {
        throw std::invalid_argument("unknown department: " + department);
    }
    return *it->second;
}

void AcquisitionManager::addVendorOffer(const std::string& resourceId,
                                       const std::string& vendor,
                                       Money unitPrice) {
    (void)catalog_.get(resourceId);
    if (vendor.empty())
        throw std::invalid_argument("vendor name must not be empty");
    if (unitPrice.isNegative())
        throw std::invalid_argument("vendor price must not be negative");
    auto& offers = vendorOffers_[resourceId];
    for (auto& offer : offers) {
        if (offer.vendor == vendor) {
            offer.unitPrice = unitPrice;
            return;
        }
    }
    offers.push_back(VendorOffer{vendor, unitPrice});
}

std::vector<VendorOffer> AcquisitionManager::vendorOffers(
    const std::string& resourceId) const {
    (void)catalog_.get(resourceId);
    const auto it = vendorOffers_.find(resourceId);
    return it == vendorOffers_.end() ? std::vector<VendorOffer>{} : it->second;
}

std::pair<Money, std::string> AcquisitionManager::bestOffer(
    const Resource& resource, int quantity) const {
    const auto it = vendorOffers_.find(resource.id());
    if (it == vendorOffers_.end() || it->second.empty())
        return {resource.costFor(quantity), {}};
    Money bestCost = resource.costForUnitPrice(quantity, it->second.front().unitPrice);
    std::string bestVendor = it->second.front().vendor;
    for (const auto& offer : it->second) {
        const Money cost = resource.costForUnitPrice(quantity, offer.unitPrice);
        if (cost < bestCost) {
            bestCost = cost;
            bestVendor = offer.vendor;
        }
    }
    return {bestCost, bestVendor};
}

void AcquisitionManager::setTaxRates(TaxRates rates) {
    if (rates.printPercent < 0 || rates.printPercent > 100 ||
        rates.electronicPercent < 0 || rates.electronicPercent > 100) {
        throw std::invalid_argument("tax rates must be between 0 and 100 percent");
    }
    taxRates_ = rates;
}

void AcquisitionManager::setTitleLimit(ResourceCategory category,
                                       std::size_t limit) {
    titleLimits_[category] = limit;
}

void AcquisitionManager::removeTitleLimit(ResourceCategory category) {
    titleLimits_.erase(category);
}

std::optional<std::size_t> AcquisitionManager::titleLimit(
    ResourceCategory category) const {
    const auto it = titleLimits_.find(category);
    if (it == titleLimits_.end()) return std::nullopt;
    return it->second;
}

std::size_t AcquisitionManager::titlesPurchased(
    ResourceCategory category) const {
    const auto it = purchasedTitles_.find(category);
    return it == purchasedTitles_.end() ? 0 : it->second.size();
}

Money AcquisitionManager::quote(const std::string& id, int quantity) const {
    const Resource& resource = catalog_.get(id);
    return bestOffer(resource, quantity).first;
}

Money AcquisitionManager::calculatePostTaxCost(
    const Resource& resource, int quantity) const {
    const Money preTax = bestOffer(resource, quantity).first;
    const int rate = resource.isDigital()
                         ? taxRates_.electronicPercent
                         : taxRates_.printPercent;
    const std::int64_t base = preTax.minorUnits();

    // Round tax to the nearest minor currency unit.
    // Splitting the calculation reduces the risk of integer overflow.
    const std::int64_t whole = base / 100;
    const std::int64_t remainder = base % 100;

    if (rate != 0 &&
        whole > (std::numeric_limits<std::int64_t>::max() - 100) / rate) {
        throw std::overflow_error("post-tax cost is too large");
    }

    const std::int64_t tax =
        whole * rate + (remainder * rate + 50) / 100;

    if (base > std::numeric_limits<std::int64_t>::max() - tax) {
        throw std::overflow_error("post-tax cost is too large");
    }

    return Money::fromMinor(base + tax, preTax.currencyCode());
}

Money AcquisitionManager::quotePostTax(const std::string& id,
                                       int quantity) const {
    return calculatePostTaxCost(catalog_.get(id), quantity);
}

bool AcquisitionManager::canPurchase(const std::string& id, int quantity,
                                     std::string* reason) const {
    return canPurchase(id, quantity, "General", reason);
}

bool AcquisitionManager::canPurchase(const std::string& id, int quantity,
                                     const std::string& department,
                                     std::string* reason) const {
    std::string why;

    try {
        (void)budgetFor(department);
    } catch (const std::invalid_argument& e) {
        why = e.what();
    }

    if (why.empty()) {
      if (const Resource* r = catalog_.find(id)) {
        if (quantity <= 0) {
            why = "quantity must be positive";
        } else {
            const auto limit = titleLimit(r->category());
            const auto titles = purchasedTitles_.find(r->category());
            const bool alreadyPurchased =
                titles != purchasedTitles_.end() &&
                titles->second.count(id) != 0;

            if (limit && !alreadyPurchased &&
                titlesPurchased(r->category()) >= *limit) {
                why = std::string(categoryName(r->category())) +
                      " title limit exceeded: limit " +
                      std::to_string(*limit);
            } else {
                const Money postTaxCost = calculatePostTaxCost(*r, quantity);
                why = budgetFor(department).check(r->category(), quantity,
                                                   postTaxCost);
            }
        }
      } else {
          why = "resource not found: " + id;
      }
    }

    if (reason) {
        *reason = why;
    }
    return why.empty();
}

PurchaseRecord& AcquisitionManager::record(
    const Resource* r, const std::string& id, int qty, Money cost,
    Money postTaxCost, bool approved, std::string reason) {
    history_.push_back(PurchaseRecord{
        nextOrderNo_++, id, r ? r->title() : std::string("(unknown)"),
        r ? r->category() : ResourceCategory::Book, qty, cost, postTaxCost,
        approved, std::move(reason), RecordType::Purchase, 0, "General", {}});
    return history_.back();
}

const PurchaseRecord& AcquisitionManager::purchase(const std::string& id,
                                                    int quantity) {
    return purchase(id, quantity, "General");
}

const PurchaseRecord& AcquisitionManager::purchase(
    const std::string& id, int quantity, const std::string& department) {
    Budget& departmentBudget = budgetFor(department);
    const Resource& r = catalog_.get(id);

    if (quantity <= 0) {
        throw std::invalid_argument("quantity must be positive");
    }

    const auto selectedOffer = bestOffer(r, quantity);
    const Money preTaxCost = selectedOffer.first;
    const Money postTaxCost = calculatePostTaxCost(r, quantity);

    const auto limit = titleLimit(r.category());
    const auto titles = purchasedTitles_.find(r.category());
    const bool alreadyPurchased =
        titles != purchasedTitles_.end() &&
        titles->second.count(id) != 0;

    if (limit && !alreadyPurchased &&
        titlesPurchased(r.category()) >= *limit) {
        throw QuotaExceededError(
            std::string(categoryName(r.category())) +
            " title limit exceeded: limit " + std::to_string(*limit));
    }

    departmentBudget.commit(r.category(), quantity, postTaxCost);
    catalog_.addHoldings(id, quantity);
    purchasedTitles_[r.category()].insert(id);

    PurchaseRecord& result =
        record(&r, id, quantity, preTaxCost, postTaxCost, true, {});
    result.department = department;
    result.vendor = selectedOffer.second;
    return result;
}

const PurchaseRecord& AcquisitionManager::cancel(int orderNo) {
    auto original = history_.end();
    for (auto it = history_.begin(); it != history_.end(); ++it) {
        if (it->orderNo == orderNo) {
            original = it;
            break;
        }
    }

    if (original == history_.end()) {
        throw std::invalid_argument("unknown order number: " +
                                    std::to_string(orderNo));
    }
    if (original->type != RecordType::Purchase || !original->approved) {
        throw std::invalid_argument("order is not an approved purchase");
    }
    if (cancelledOrderNos_.count(orderNo) != 0) {
        throw std::invalid_argument("order has already been cancelled");
    }

    const std::string id = original->resourceId;
    const ResourceCategory category = original->category;
    const int quantity = original->quantity;
    const Money preTaxCost = original->cost;
    const Money postTaxCost = original->postTaxCost;
    const std::string title = original->title;
    const std::string department = original->department;
    const std::string vendor = original->vendor;
    Budget& departmentBudget = budgetFor(department);

    if (!catalog_.contains(id) || catalog_.holdings(id) < quantity) {
        throw std::invalid_argument(
            "catalog holdings are insufficient to cancel this order");
    }

    history_.reserve(history_.size() + 1);
    PurchaseRecord cancellation{
        nextOrderNo_, id, title, category, quantity, preTaxCost,
        postTaxCost, true, "cancellation of order #" + std::to_string(orderNo),
        RecordType::Cancellation, orderNo, department, vendor};
    auto inserted = cancelledOrderNos_.insert(orderNo);
    try {
        departmentBudget.refund(category, quantity, postTaxCost);
        catalog_.addHoldings(id, -quantity);
        history_.push_back(std::move(cancellation));
        ++nextOrderNo_;
    } catch (...) {
        cancelledOrderNos_.erase(inserted.first);
        throw;
    }

    bool anotherActivePurchase = false;
    for (const auto& rec : history_) {
        if (rec.type == RecordType::Purchase && rec.approved &&
            rec.resourceId == id &&
            cancelledOrderNos_.count(rec.orderNo) == 0) {
            anotherActivePurchase = true;
            break;
        }
    }
    if (!anotherActivePurchase) {
        auto titles = purchasedTitles_.find(category);
        if (titles != purchasedTitles_.end()) {
            titles->second.erase(id);
        }
    }

    return history_.back();
}

std::vector<PurchaseRecord> AcquisitionManager::processBatch(
    const std::vector<PurchaseRequest>& reqs) {
    return processBatch(reqs, false);
}

std::vector<PurchaseRecord> AcquisitionManager::processBatch(
    const std::vector<PurchaseRequest>& reqs, bool allOrNothing) {
    if (!allOrNothing) {
        std::vector<PurchaseRecord> results;
        results.reserve(reqs.size());

        for (const auto& req : reqs) {
            const Resource* r = catalog_.find(req.resourceId);
            Money preTaxCost;
            Money postTaxCost;
            std::string why;

            if (!r) {
                why = "resource not found: " + req.resourceId;
            } else if (req.quantity <= 0) {
                why = "quantity must be positive";
            } else {
                const auto selectedOffer = bestOffer(*r, req.quantity);
                preTaxCost = selectedOffer.first;
                postTaxCost = calculatePostTaxCost(*r, req.quantity);
                (void)canPurchase(req.resourceId, req.quantity, req.department,
                                  &why);
            }

            if (why.empty()) {
                results.push_back(
                    purchase(req.resourceId, req.quantity, req.department));
            } else {
                PurchaseRecord& rejected =
                    record(r, req.resourceId, req.quantity, preTaxCost,
                           postTaxCost, false, why);
                rejected.department = req.department;
                if (r && req.quantity > 0) {
                    rejected.vendor = bestOffer(*r, req.quantity).second;
                }
                results.push_back(rejected);
            }
        }
        return results;
    }

    struct PendingRequest {
        const Resource* resource;
        Money preTaxCost;
        Money postTaxCost;
        std::string reason;
        std::string vendor;
    };

    std::vector<PendingRequest> pending;
    pending.reserve(reqs.size());

    // Preserve aliases: two department names may refer to the same Budget.
    std::map<const Budget*, Budget> simulatedBudgets;
    for (const auto& entry : departmentBudgets_) {
        simulatedBudgets.emplace(entry.second, *entry.second);
    }

    auto simulatedTitles = purchasedTitles_;
    std::string failure;

    for (const auto& req : reqs) {
        const Resource* resource = catalog_.find(req.resourceId);
        PendingRequest item{resource, Money{}, Money{}, {}, {}};

        if (!resource) {
            item.reason = "resource not found: " + req.resourceId;
        } else if (req.quantity <= 0) {
            item.reason = "quantity must be positive";
        } else {
            try {
                const Budget& actualBudget = budgetFor(req.department);
                (void)actualBudget;
                const auto selectedOffer = bestOffer(*resource, req.quantity);
                item.preTaxCost = selectedOffer.first;
                item.vendor = selectedOffer.second;
                item.postTaxCost =
                    calculatePostTaxCost(*resource, req.quantity);

                const auto limit = titleLimit(resource->category());
                auto& titles = simulatedTitles[resource->category()];
                const bool alreadyPurchased =
                    titles.count(req.resourceId) != 0;

                if (limit && !alreadyPurchased && titles.size() >= *limit) {
                    item.reason =
                        std::string(categoryName(resource->category())) +
                        " title limit exceeded: limit " +
                        std::to_string(*limit);
                } else {
                    Budget& simulated = simulatedBudgets.at(&actualBudget);
                    item.reason = simulated.check(
                        resource->category(), req.quantity, item.postTaxCost);
                    if (item.reason.empty()) {
                        simulated.commit(resource->category(), req.quantity,
                                         item.postTaxCost);
                        titles.insert(req.resourceId);
                    }
                }
            } catch (const std::invalid_argument& error) {
                item.reason = error.what();
            }
        }

        if (!item.reason.empty() && failure.empty()) {
            failure = item.reason;
        }
        pending.push_back(std::move(item));
    }

    std::vector<PurchaseRecord> results;
    results.reserve(reqs.size());

    if (!failure.empty()) {
        const std::string abortReason =
            "batch aborted: another request was rejected";
        for (std::size_t i = 0; i < reqs.size(); ++i) {
            const auto& req = reqs[i];
            const auto& item = pending[i];
            std::string reason = item.reason.empty()
                                     ? abortReason
                                     : item.reason;
            PurchaseRecord& rejected =
                record(item.resource, req.resourceId, req.quantity,
                       item.preTaxCost, item.postTaxCost, false,
                       std::move(reason));
            rejected.department = req.department;
            rejected.vendor = item.vendor;
            results.push_back(rejected);
        }
        return results;
    }

    for (const auto& req : reqs) {
        results.push_back(
            purchase(req.resourceId, req.quantity, req.department));
    }
    return results;
}

Money AcquisitionManager::totalSpent() const {
    Money sum;
    for (const auto& rec : history_) {
        if (rec.type == RecordType::Purchase && rec.approved &&
            cancelledOrderNos_.count(rec.orderNo) == 0) {
            sum += rec.postTaxCost;
        }
    }
    return sum;
}

void AcquisitionManager::printReport(std::ostream& os) const {
    os << "Order history (" << history_.size() << " orders)\n";

    Money totalPreTax;
    Money totalPostTax;

    for (const auto& rec : history_) {
        const bool cancelled =
            rec.type == RecordType::Purchase &&
            cancelledOrderNos_.count(rec.orderNo) != 0;
        const char* status =
            rec.type == RecordType::Cancellation ? "CANCELLED"
            : !rec.approved ? "REJECTED"
            : cancelled ? "CANCELLED" : "APPROVED";

        os << "  #" << std::setw(3) << std::left << rec.orderNo << " "
           << status << "  "
           << std::setw(6) << rec.resourceId << " x"
           << std::setw(3) << rec.quantity << " "
           << "pre-tax " << std::setw(12) << std::right
           << rec.cost.toString() << " post-tax "
           << std::setw(12) << rec.postTaxCost.toString() << std::left
           << "  " << rec.title
           << "  [Department: " << rec.department << "]";
        if (!rec.vendor.empty()) os << "  [Vendor: " << rec.vendor << "]";

        if (rec.type == RecordType::Cancellation) {
            os << "\n        " << rec.reason;
            os << " (original order #" << rec.originalOrderNo << ")";
        } else if (!rec.approved) {
            os << "\n        reason: " << rec.reason;
        } else if (!cancelled) {
            totalPreTax += rec.cost;
            totalPostTax += rec.postTaxCost;
        }

        os << "\n";
    }

    os << "Total pre-tax: " << totalPreTax << "\n";
    os << "Total post-tax: " << totalPostTax << "\n";
    // Retain the existing summary label; spent includes tax.
    os << "Total spent: " << totalSpent() << "\n";
}

}  // namespace bookmgmt
