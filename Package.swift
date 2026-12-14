// swift-tools-version:6.0
import PackageDescription

// Release manifest. Each release's tag points this at that release's archive and
// checksum (on a commit that sits on no branch), so depend on a version tag, not on
// a branch.
let package = Package(
    name: "Core-PPSSPP",
    platforms: [.iOS(.v17), .tvOS(.v17), .macOS(.v14), .macCatalyst(.v17)],
    products: [.library(name: "libppsspp", targets: ["libppsspp"])],
    targets: [
        .binaryTarget(
            name: "libppsspp",
            url: "https://github.com/Provenance-Emu/Core-PPSSPP/releases/download/v0.1.0/libppsspp.xcframework.zip",
            checksum: "ffb67179f1c6fb8b29c872a83aab029bd24928e9970c17d2698f174464edc9d3"
        )
    ]
)
