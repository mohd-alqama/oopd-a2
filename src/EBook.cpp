#include "bookmgmt/EBook.h"

#include <ostream>
#include <utility>

#include "bookmgmt/Book.h"

namespace bookmgmt {

const char* eBookFormatName(EBookFormat format) {
    switch (format) {
        case EBookFormat::PDF: return "PDF";
        case EBookFormat::EPUB: return "EPUB";
        case EBookFormat::HTML: return "HTML";
    }
    return "Unknown";
}

EBook::EBook(std::string id, std::string title,
             std::vector<std::string> authors, std::string isbn,
             std::string publisher, int year, Money pricePerSeat,
             std::string accessUrl, EBookFormat format, bool drmProtected,
             LicenseModel license, Money platformFee)
    : ElectronicResource(std::move(id), std::move(title),
                         std::move(publisher), year, pricePerSeat,
                         std::move(accessUrl), license, platformFee),
      authors_(std::move(authors)),
      isbn_(std::move(isbn)),
      format_(format),
      drmProtected_(drmProtected) {}

void EBook::printDetails(std::ostream& os) const {
    ElectronicResource::printDetails(os);
    os << "  authors: " << joinAuthors(authors_) << "\n"
       << "  isbn: " << isbn_ << "\n"
       << "  file format: " << eBookFormatName(format_) << "\n"
       << "  DRM protected: " << (drmProtected_ ? "yes" : "no") << "\n";
}

/*
 * Book and EBook duplicate the authors and ISBN fields, their accessors,
 * and the code that prints authors and ISBN. A shared BookMetadata base
 * class or reusable metadata component could hold these common fields
 * and behavior to reduce the duplication.
 */

}  // namespace bookmgmt
