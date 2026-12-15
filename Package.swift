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
            url: "https://github.com/Provenance-Emu/Core-PPSSPP/releases/download/v0.1.2/libppsspp.xcframework.zip",
            checksum: "50b39b9aa890b76dea5dd74474766cb96511ea982f61b000cf9721724984a92d"
        )
    ]
)
