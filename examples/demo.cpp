// Q16: test assertions use the standard <cassert> assert facility.
// Demo: builds a small catalog, sets a budget with per-category quotas,
// and runs a batch of purchase requests through the acquisition manager.

#include <iostream>
#include <stdexcept>

#include "bookmgmt/bookmgmt.h"

using namespace bookmgmt;

int main() {
    Catalog catalog;


    catalog.emplace<Journal>("J001", "Journal of Computer Science",
                             "1234-5678", 12, "Academic Press", 2025,
                             Money::of(500), 3);

    catalog.emplace<Book>("B001", "Clean Code", std::vector<std::string>{"Robert C. Martin"},
                          "978-0132350884", "Prentice Hall", 2008, Money::of(450));
    catalog.emplace<Book>("B002", "The C++ Programming Language",
                          std::vector<std::string>{"Bjarne Stroustrup"}, "978-0321563842",
                          "Addison-Wesley", 2013, Money::of(1200), 4, Binding::Hardcover);
    catalog.emplace<ElectronicResource>("R001", "IEEE Xplore Digital Library", "IEEE", 2026,
                                        Money::of(150), "https://ieeexplore.example",
                                        LicenseModel::AnnualSubscription, Money::of(2000));
    catalog.emplace<ElectronicResource>("R002", "MATLAB Campus Licence", "MathWorks", 2026,
                                        Money::of(400), "https://licensing.example/matlab",
                                        LicenseModel::Perpetual);

    catalog.emplace<EBook>(
        "EB001", "Modern C++ Guide",
        std::vector<std::string>{"A. Author", "B. Writer"},
        "978-9876543210", "Digital Press", 2026,
        Money::of(100), "https://ebooks.example/modern-cpp",
        EBookFormat::PDF, true, LicenseModel::AnnualSubscription,
        Money::of(250));

    // Q3: AudioBook reuses digital access and seat-based pricing.
    catalog.emplace<AudioBook>(
        "AB001", "Introduction to Programming Audio",
        "Alex Narrator", 240, "Digital Press", 2026,
        Money::of(80), "https://audio.example/programming",
        LicenseModel::AnnualSubscription, Money::of(150));

    // Q3: Thesis defaults to a zero unit price.
    catalog.emplace<Thesis>(
        "T001", "Efficient Algorithms for Data Processing",
        "Example University", "M.Tech", "Dr. Supervisor",
        "University Press", 2025);

    std::cout << "=== Catalog ===\n";
    for (const Resource* r : catalog.all()) std::cout << r->summary() << "\n";

    std::cout << "\n=== Details of R001 ===\n" << catalog.get("R001");


    std::cout << "\n=== Journal details ===\n" << catalog.get("J001");
    std::cout << "Cost of 2 copies for 3 years: "
              << catalog.get("J001").costFor(2) << "\n";

    std::cout << "\n=== EBook details ===\n" << catalog.get("EB001");
    std::cout << "Cost of 3 EBook seats: "
              << catalog.get("EB001").costFor(3) << "\n";

    std::cout << "\n=== AudioBook details ===\n" << catalog.get("AB001");
    std::cout << "Cost of 3 AudioBook seats: "
              << catalog.get("AB001").costFor(3) << "\n";

    std::cout << "\n=== Thesis details ===\n" << catalog.get("T001");
    std::cout << "Cost of 1 thesis: "
              << catalog.get("T001").costFor(1) << "\n";


    Budget budget(Money::of(25000));
    budget.setQuota(ResourceCategory::Book, {10, Money::of(9000)});
    budget.setQuota(ResourceCategory::ElectronicResource, {40, Money::of(12000)});
    budget.setQuota(ResourceCategory::Journal, {5, Money::of(5000)});
    budget.setQuota(ResourceCategory::EBook, {10, Money::of(4000)});
    budget.setQuota(ResourceCategory::AudioBook, {10, Money::of(3000)});
    budget.setQuota(ResourceCategory::Thesis, {10, Money::of(1000)});

    AcquisitionManager acq(catalog, budget);

    // Q6: configurable taxes for print and electronic acquisitions.
    // Rates are percentages; adjust these values as required.
    acq.setTaxRates({10, 5});

    std::cout << "\n=== Quotes ===\n";
    std::cout << "5 copies of B002 (pre-tax) = "
              << acq.quote("B002", 5) << "\n";
    std::cout << "5 copies of B002 (post-tax) = "
              << acq.quotePostTax("B002", 5) << "\n";
    std::cout << "3 seats of R001 (pre-tax) = "
              << acq.quote("R001", 3) << "\n";
    std::cout << "3 seats of R001 (post-tax) = "
              << acq.quotePostTax("R001", 3) << "\n";
    std::cout << "Tax rates: print 10%, electronic 5%\n";
    std::cout << "5 copies of B002  = " << acq.quote("B002", 5) << "\n";
    std::cout << "10 copies of B001 = " << acq.quote("B001", 10)
              << "  (10% bulk discount)\n";
    std::cout << "20 seats of R001  = " << acq.quote("R001", 20)
              << "  (incl. platform fee)\n";
    std::cout << "51 seats of R001  = " << acq.quote("R001", 51)
              << "  (seats after 50 at half price, incl. platform fee)\n";

    acq.processBatch({
        {"B001", 4},   // 1800  ok
        {"B002", 5},   // 7200  ok  -> book spend 9000
        {"B001", 1},   // 450   rejected: book spend quota exhausted
        {"R001", 20},  // 5000  ok
        {"R002", 25},  // 10000 rejected: e-resource unit quota (20 seats left)
        {"R002", 15},  // 6000  ok  -> e-resource spend 11000
        {"R002", 5},   // 2000  rejected: e-resource spend quota (1000 left)
        {"X999", 1},   // rejected: unknown id
        {"J001", 1},  // one annual journal subscription
        {"EB001", 3}, // EBook seats, including the platform fee
        {"EB001", 3}, // EBook seats, including the platform fee
        {"AB001", 2}, // AudioBook seats, including the platform fee
        {"T001", 1},  // Thesis, free by default
    });

    std::cout << "\n=== Acquisition report ===\n";
    acq.printReport(std::cout);

    std::cout << "\n=== Budget ===\n";
    budget.print(std::cout);

    std::cout << "\n=== Holdings ===\n";
    for (const Resource* r : catalog.all())
        std::cout << "  " << r->id() << ": " << catalog.holdings(r->id())
                  << (r->isDigital() ? " seats" : " copies") << "\n";

    // Direct purchase: errors are reported with exceptions
    std::cout << "\n=== Direct purchase that breaks a quota ===\n";
    try {
        acq.purchase("B002", 1);
    } catch (const QuotaExceededError& e) {
        std::cout << "QuotaExceededError: " << e.what() << "\n";
    }
    // Q7: Limit the number of distinct titles purchased per category.
    std::cout << "\n=== Q7: Category title limits ===\n";
    Catalog titleCatalog;
    titleCatalog.emplace<Book>(
        "L001", "Title Limit Example One", std::vector<std::string>{"Author"},
        "ISBN-L001", "Press", 2026, Money::of(10));
    titleCatalog.emplace<Book>(
        "L002", "Title Limit Example Two", std::vector<std::string>{"Author"},
        "ISBN-L002", "Press", 2026, Money::of(10));

    Budget titleBudget(Money::of(1000));
    AcquisitionManager titleAcq(titleCatalog, titleBudget);
    titleAcq.setTitleLimit(ResourceCategory::Book, 1);
    titleAcq.purchase("L001", 2);  // Two copies, one distinct title.
    titleAcq.purchase("L001", 1);  // Same title: still one title slot.

    std::string titleReason;
    if (!titleAcq.canPurchase("L002", 1, &titleReason)) {
        std::cout << "New title rejected: " << titleReason << "\n";
    }
    std::cout << "Distinct Book titles purchased: "
              << titleAcq.titlesPurchased(ResourceCategory::Book) << "\n";

    // Q8: Cancel an approved purchase and show the refund and history.
    std::cout << "\n=== Q8: Order cancellation ===\n";
    Catalog cancelCatalog;
    cancelCatalog.emplace<Book>(
        "C001", "Cancellation Demo Book", std::vector<std::string>{"Author"},
        "ISBN-C001", "Press", 2026, Money::of(100));

    Budget cancelBudget(Money::of(500));
    cancelBudget.setQuota(ResourceCategory::Book, {5, Money::of(400)});
    AcquisitionManager cancelAcq(cancelCatalog, cancelBudget);
    cancelAcq.setTaxRates({10, 0});

    const auto& cancelPurchase = cancelAcq.purchase("C001", 2);
    const int cancelOrderNo = cancelPurchase.orderNo;
    std::cout << "Before cancellation: holdings "
              << cancelCatalog.holdings("C001") << ", budget spent "
              << cancelBudget.spent() << "\n";

    const auto& cancelRecord = cancelAcq.cancel(cancelOrderNo);
    std::cout << "Cancellation record #" << cancelRecord.orderNo
              << " references order #" << cancelRecord.originalOrderNo << "\n";
    std::cout << "After cancellation: holdings "
              << cancelCatalog.holdings("C001") << ", budget spent "
              << cancelBudget.spent() << "\n";
    cancelAcq.printReport(std::cout);

    // Q9: Each department uses its own budget and category quotas.
    std::cout << "\n=== Q9: Department budgets ===\n";
    Catalog departmentCatalog;
    departmentCatalog.emplace<Book>(
        "D001", "Department Budget Demo", std::vector<std::string>{"Author"},
        "ISBN-D001", "Press", 2026, Money::of(100));

    Budget generalBudget(Money::of(1000));
    Budget csBudget(Money::of(250));
    Budget physicsBudget(Money::of(500));
    csBudget.setQuota(ResourceCategory::Book, {2, Money::of(200)});
    physicsBudget.setQuota(ResourceCategory::Book, {4, Money::of(400)});

    AcquisitionManager departmentAcq(departmentCatalog, generalBudget);
    departmentAcq.addDepartment("Computer Science", csBudget);
    departmentAcq.addDepartment("Physics", physicsBudget);

    const auto& csPurchase =
        departmentAcq.purchase("D001", 2, "Computer Science");
    const int csOrderNo = csPurchase.orderNo;
    std::cout << "Computer Science spent after purchase: "
              << csBudget.spent() << "\n";

    departmentAcq.processBatch({
        {"D001", 1, "Physics"},
        {"D001", 1, "Chemistry"}
    });
    std::cout << "Physics spent after batch: " << physicsBudget.spent()
              << "\n";
    std::cout << "General budget spent: " << generalBudget.spent() << "\n";

    departmentAcq.cancel(csOrderNo);
    std::cout << "Computer Science spent after cancellation: "
              << csBudget.spent() << "\n";
    departmentAcq.printReport(std::cout);

    // Q10: Carry forward a configurable percentage of unspent funds.
    std::cout << "\n=== Q10: Year-end budget rollover ===\n";
    Budget currentYear(Money::of(1000));
    currentYear.setQuota(ResourceCategory::Book, {10, Money::of(700)});
    currentYear.commit(ResourceCategory::Book, 2, Money::of(300));
    Budget nextYear = currentYear.rollover(60);
    std::cout << "Current-year remaining: " << currentYear.remaining() << "\n";
    std::cout << "Carry-forward percentage: 60%\n";
    std::cout << "Next-year budget: " << nextYear.total() << "\n";
    std::cout << "Next-year spending: " << nextYear.spent() << "\n";
    nextYear.print(std::cout);


    // Q11 — All-or-Nothing Batch
    std::cout << "\n=== Q11: All-or-Nothing Batch ===\n";
    {
        Catalog batchCatalog;
        batchCatalog.emplace<Book>(
            "BATCH-001", "Batch Book One",
            std::vector<std::string>{"Author One"}, "ISBN-BATCH-001",
            "Example Press", 2026, Money::of(100));
        batchCatalog.emplace<Book>(
            "BATCH-002", "Batch Book Two",
            std::vector<std::string>{"Author Two"}, "ISBN-BATCH-002",
            "Example Press", 2026, Money::of(100));

        Budget batchBudget(Money::of(150));
        AcquisitionManager batchManager(batchCatalog, batchBudget);

        const std::vector<PurchaseRequest> batchRequests{
            {"BATCH-001", 1, "General"},
            {"BATCH-002", 1, "General"}
        };

        const auto batchResults = batchManager.processBatch(batchRequests, true);
        for (const auto& result : batchResults) {
            std::cout << result.resourceId << ": "
                      << (result.approved ? "approved" : "rejected");
            if (!result.approved) {
                std::cout << " (" << result.reason << ")";
            }
            std::cout << '\n';
        }

        std::cout << "Budget spent after aborted batch: "
                  << batchBudget.spent().toString() << '\n';
        std::cout << "Holdings after aborted batch: "
                  << batchCatalog.holdings("BATCH-001") +
                     batchCatalog.holdings("BATCH-002") << '\n';
    }


    // Q12: vendor offers and automatic selection of the cheapest supplier.
    Catalog vendorCatalog;
    vendorCatalog.emplace<Book>(
        "VENDOR-DEMO", "Vendor Selection Example",
        std::vector<std::string>{"Example Author"}, "ISBN-VENDOR",
        "Example Press", 2026, Money::of(100));
    Budget vendorBudget(Money::of(500));
    AcquisitionManager vendorAcq(vendorCatalog, vendorBudget);
    vendorAcq.addVendorOffer("VENDOR-DEMO", "Supplier One", Money::of(95));
    vendorAcq.addVendorOffer("VENDOR-DEMO", "Supplier Two", Money::of(80));
    std::cout << "\n=== Q12: vendor offers ===\n";
    std::cout << "Cheapest quote for two copies: "
              << vendorAcq.quote("VENDOR-DEMO", 2) << "\n";
    const auto& vendorOrder = vendorAcq.purchase("VENDOR-DEMO", 2);
    std::cout << "Selected vendor: " << vendorOrder.vendor << "\n";
    vendorAcq.printReport(std::cout);

    // Q13: search catalogue entries by author, identifier, and year range.
    Catalog searchCatalog;
    searchCatalog.emplace<Book>(
        "S001", "Algorithms in Practice", std::vector<std::string>{"R. Kumar"},
        "978-SEARCH-001", "Academic Press", 2020, Money::of(50));
    searchCatalog.emplace<EBook>(
        "S002", "Modern Algorithms", std::vector<std::string>{"R. Kumar"},
        "978-SEARCH-002", "Digital Press", 2023, Money::of(25),
        "https://example.com/algorithms", EBookFormat::PDF, false);
    searchCatalog.emplace<Journal>(
        "S003", "Computing Review", "2049-3630", 4,
        "Research Press", 2022, Money::of(30));

    std::cout << "\n=== Q13: catalogue searches ===\n";
    std::cout << "Resources by author R. Kumar:\n";
    for (const Resource* resource : searchCatalog.searchAuthor("r. kumar"))
        std::cout << "  " << resource->id() << " — " << resource->title() << '\n';

    const auto identifierMatches = searchCatalog.searchIdentifier("2049-3630");
    std::cout << "ISSN 2049-3630 matches: " << identifierMatches.size() << '\n';

    std::cout << "Resources published from 2020 through 2022:\n";
    for (const Resource* resource : searchCatalog.searchYearRange(2020, 2022))
        std::cout << "  " << resource->id() << " (" << resource->year() << ")\n";


    // Q14: print lending and concurrent electronic sessions.
    Catalog lendingCatalog;
    lendingCatalog.emplace<Book>(
        "LEND-B1", "Library Lending Example",
        std::vector<std::string>{"Demo Author"}, "ISBN-LEND-1",
        "Example Press", 2025, Money::of(20));
    lendingCatalog.emplace<EBook>(
        "LEND-EB1", "Online Reference Example",
        std::vector<std::string>{"Demo Author"}, "ISBN-LEND-2",
        "Digital Press", 2025, Money::of(5), "https://example.com/reference",
        EBookFormat::EPUB, false);
    lendingCatalog.addHoldings("LEND-B1", 2);
    lendingCatalog.addHoldings("LEND-EB1", 2);

    std::cout << "\n=== Q14: lending ===\n";
    lendingCatalog.borrowCopy("LEND-B1", "PATRON-001");
    std::cout << "Print copies available after borrowing: "
              << lendingCatalog.availableCopies("LEND-B1") << '\n';
    lendingCatalog.returnCopy("LEND-B1", "PATRON-001");
    std::cout << "Print copies available after return: "
              << lendingCatalog.availableCopies("LEND-B1") << '\n';

    lendingCatalog.openSession("LEND-EB1", "PATRON-001");
    lendingCatalog.openSession("LEND-EB1", "PATRON-002");
    std::cout << "Electronic sessions active: "
              << lendingCatalog.activeSessions("LEND-EB1") << '\n';
    lendingCatalog.closeSession("LEND-EB1", "PATRON-001");
    std::cout << "Licensed seats available after closing a session: "
              << lendingCatalog.availableSeats("LEND-EB1") << '\n';

    // Q15: currency-aware Money operations.
    std::cout << "\n=== Q15: currency-aware money ===\n";
    const Money usdAmount = Money::of(25, 50, "USD");
    const Money usdFee = Money::of(4, 25, "USD");
    std::cout << "Amount: " << usdAmount << " " << usdAmount.currencyCode()
              << '\n';
    std::cout << "Amount plus fee: " << (usdAmount + usdFee) << " "
              << usdAmount.currencyCode() << '\n';
    try {
        const Money eurAmount = Money::of(10, 0, "EUR");
        std::cout << "Mixed-currency total: " << (usdAmount + eurAmount)
                  << '\n';
    } catch (const std::invalid_argument& error) {
        std::cout << "Mixed-currency operation rejected: " << error.what()
                  << '\n';
    }

    return 0;
}
