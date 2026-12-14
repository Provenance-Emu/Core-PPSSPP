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
            url: "https://github.com/Provenance-Emu/Core-PPSSPP/releases/download/v0.1.1/libppsspp.xcframework.zip",
            checksum: "82b7887988bf82e151dec8a3a033a6ecfcfd17324e4aab942e206f15333ab64a"
        )
    ]
)
