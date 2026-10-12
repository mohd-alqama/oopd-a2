// Name: MOHD ALQAMA | Roll No: MT26063
#include "bookmgmt/MT26063_EBook.h"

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
      drmProtected_(drmProtected) {
    switch (format_) {
        case EBookFormat::PDF:
        case EBookFormat::EPUB:
        case EBookFormat::HTML:
            break;
        default:
            throw std::invalid_argument("invalid eBook format");
    }
}

void EBook::printDetails(std::ostream& os) const {
    ElectronicResource::printDetails(os);
    os << "  authors: " << joinAuthors(authors_) << "\n"
       << "  isbn: " << isbn_ << "\n"
       << "  file format: " << eBookFormatName(format_) << "\n"
       << "  DRM protected: " << (drmProtected_ ? "yes" : "no") << "\n";
}

/*
 * An EBook is also a kind of Book, but it inherits from ElectronicResource
 * to reuse digital-resource pricing and access details. Book and EBook
 * duplicate the authors and ISBN fields, their accessors, and their printing.
 * A shared BookMetadata base class or reusable metadata component could
 * centralize these common fields and behaviors to reduce duplication.
 */

}  // namespace bookmgmt
