#pragma once
// AcquisitionManager: turns purchase requests into orders, enforcing the
// Budget's quotas, updating Catalog holdings and keeping an order history.

#include <cstddef>
#include <iosfwd>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "bookmgmt/Budget.h"
#include "bookmgmt/Catalog.h"

namespace bookmgmt {

struct PurchaseRequest {
    std::string resourceId;
    int quantity;  // copies for print, seats for electronic
    std::string department = "General";
};

struct VendorOffer {
    std::string vendor;
    Money unitPrice;
};

struct TaxRates {
    int printPercent = 0;
    int electronicPercent = 0;
};

enum class RecordType { Purchase, Cancellation };

struct PurchaseRecord {
    int orderNo;
    std::string resourceId;
    std::string title;
    ResourceCategory category;
    int quantity;
    Money cost;  // pre-tax cost; retained for compatibility
    Money postTaxCost;
    bool approved;
    std::string reason;
    RecordType type = RecordType::Purchase;
    int originalOrderNo = 0;  // Set on cancellation records.
    std::string department = "General";
    std::string vendor;
};

class AcquisitionManager {
public:
    AcquisitionManager(Catalog& catalog, Budget& budget);

    // Registers an independent budget for a department.
    // The name must be non-empty and must not already be registered.
    void addDepartment(const std::string& name, Budget& budget);

    void setTaxRates(TaxRates rates);

    // Add or replace a vendor's offer for a resource.
    void addVendorOffer(const std::string& resourceId,
                        const std::string& vendor, Money unitPrice);
    std::vector<VendorOffer> vendorOffers(const std::string& resourceId) const;
    TaxRates taxRates() const { return taxRates_; }

    // Maximum number of distinct resource IDs purchasable per category.
    // A missing limit means unlimited titles.
    void setTitleLimit(ResourceCategory category, std::size_t limit);
    void removeTitleLimit(ResourceCategory category);
    std::optional<std::size_t> titleLimit(ResourceCategory category) const;
    std::size_t titlesPurchased(ResourceCategory category) const;

    // Price before tax. Throws NotFoundError.
    Money quote(const std::string& id, int quantity) const;

    // Price including tax. Throws NotFoundError.
    Money quotePostTax(const std::string& id, int quantity) const;

    // True if the purchase would be approved; if not, `reason` explains why.
    bool canPurchase(const std::string& id, int quantity,
                     std::string* reason = nullptr) const;
    bool canPurchase(const std::string& id, int quantity,
                     const std::string& department,
                     std::string* reason = nullptr) const;

    const PurchaseRecord& purchase(const std::string& id, int quantity);
    const PurchaseRecord& purchase(const std::string& id, int quantity,
                                   const std::string& department);

    // Cancels an approved purchase by order number. The original record is kept.
    const PurchaseRecord& cancel(int orderNo);

    // Processes requests sequentially by default. When allOrNothing is true,
    // no purchases are applied unless every request can be approved.
    std::vector<PurchaseRecord> processBatch(
        const std::vector<PurchaseRequest>& reqs);
    std::vector<PurchaseRecord> processBatch(
        const std::vector<PurchaseRequest>& reqs, bool allOrNothing);

    const std::vector<PurchaseRecord>& history() const { return history_; }
    Money totalSpent() const;

    void printReport(std::ostream& os) const;

private:
    Budget& budgetFor(const std::string& department);
    const Budget& budgetFor(const std::string& department) const;
    Money calculatePostTaxCost(const Resource& resource, int quantity) const;
    std::pair<Money, std::string> bestOffer(const Resource& resource,
                                            int quantity) const;

    PurchaseRecord& record(const Resource* r, const std::string& id, int qty,
                           Money cost, Money postTaxCost, bool approved,
                           std::string reason);

    Catalog& catalog_;
    Budget& budget_;
    std::map<std::string, Budget*> departmentBudgets_;
    std::map<std::string, std::vector<VendorOffer>> vendorOffers_;
    TaxRates taxRates_;
    std::map<ResourceCategory, std::size_t> titleLimits_;
    std::map<ResourceCategory, std::set<std::string>> purchasedTitles_;
    std::vector<PurchaseRecord> history_;
    std::set<int> cancelledOrderNos_;
    int nextOrderNo_ = 1;
};

}  // namespace bookmgmt
