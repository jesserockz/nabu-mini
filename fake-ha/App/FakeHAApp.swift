import SwiftUI

@main struct FakeHAApp: App {
  @StateObject private var bridge = Bridge()
  var body: some Scene { WindowGroup { ContentView(bridge: bridge) } }
}

struct ContentView: View {
  @ObservedObject var bridge: Bridge
  @AppStorage("deviceHost") private var host = "nabu-amoled.local"
  @AppStorage("deviceKey") private var key = ""
  @AppStorage("haURL") private var haURL = ""
  @AppStorage("haToken") private var token = ""

  var body: some View {
    NavigationStack {
      Form {
        Section("Nabu Mini") {
          TextField("Host or IP", text: $host)
          SecureField("api_encryption_key", text: $key)
        }
        Section("Home Assistant") {
          TextField("https://….ui.nabu.casa", text: $haURL).keyboardType(.URL)
          SecureField("Long-lived access token", text: $token)
        }
        .textInputAutocapitalization(.never)
        .autocorrectionDisabled()
        Section {
          Button(bridge.running ? "Stop" : "Start") {
            if bridge.running { bridge.stop() } else {
              bridge.deviceHost = host; bridge.deviceKey = key; bridge.haURL = haURL; bridge.haToken = token
              bridge.start()
            }
          }
          Text(bridge.status).foregroundStyle(.secondary)
        }
        Section {
          ForEach(Array(bridge.log.reversed().enumerated()), id: \.offset) { _, line in
            Text(line).font(.caption.monospaced())
          }
        } header: {
          HStack {
            Text("Log (last 100)")
            Spacer()
            Button("Clear") { bridge.clearLog() }.disabled(bridge.log.isEmpty)
          }
        }
      }
      .textInputAutocapitalization(.never)
      .navigationTitle("Fake HA")
    }
    // iOS cuts the network off for apps in the background: keep this one on screen.
    .onAppear { UIApplication.shared.isIdleTimerDisabled = true }
  }
}
