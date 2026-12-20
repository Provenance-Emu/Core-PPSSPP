// swift-tools-version:6.0
import PackageDescription

// Release manifest. Each release's tag points this at that release's archive and
// checksum (on a commit that sits on no branch), so depend on a version tag, not on
// a branch.
let package = Package(
    name: "Core-PPSSPP",
    platforms: [.iOS(.v17), .tvOS(.v17), .macOS(.v14), .macCatalyst(.v17), .visionOS(.v1)],
    products: [.library(name: "libppsspp", targets: ["libppsspp"])],
    targets: [
        .binaryTarget(
            name: "libppsspp",
            url: "https://github.com/Provenance-Emu/Core-PPSSPP/releases/download/v0.1.3/libppsspp.xcframework.zip",
            checksum: "1209749db932ff9b309426898d5c83ad2d2abcf501037b1ffed8a045e5e69059"
        )
    ]
)
