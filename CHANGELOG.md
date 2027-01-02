# Changelog

## [1.0.0](https://github.com/mrpilot2/aide/compare/v0.3.1...v1.0.0) (2027-01-02)


### ⚠ BREAKING CHANGES

* PluginContext has the new pure virtual function setCentralWidget(). Plugins must be rebuilt against this version; implementers of PluginContext must add it.
* PluginInterface has the new virtual function cannotStopReason(), so plugins must be rebuilt against this version.
* PluginContext has the new pure virtual function services(). Plugins must be rebuilt against this version; implementers of PluginContext must add it.
* PluginContext has the new pure virtual function closeChecks(). Plugins must be rebuilt against this version; implementers of PluginContext must add it.
* NotificationManagerInterface, MainWindowInterface and AppearanceManager inherit part of their functions from new base classes, AppearanceManager::registerTheme() and defineToken() return bool, and PluginContext has new pure virtual functions. Clients and plugins must be rebuilt against this version; implementers of PluginContext must add the functions.
* ActionRegistryInterface and ToolWindowManagerInterface inherit part of their functions from new base classes, and PluginContext has new pure virtual functions. Clients and plugins must be rebuilt against this version; implementers of PluginContext must add the functions.
* Application::startPlugins() returns the Required Plugins that aren't running instead of void. Clients that call it must be rebuilt against this version.
* the constructor of PluginDescriptor has a new parameter for the optional fields. Plugins and clients that call it must be rebuilt against this version.
* ActionRegistryInterface has new pure virtual functions, and unregisterAction() takes the action out of all menus and toolbars. Implementers must add the functions; clients must be rebuilt against this version.
* NotificationManagerInterface has a new pure virtual removeGroup(), and AppearanceManager::addStyleSheet() returns a StyleSheetHandle. Implementers must add removeGroup(); clients must be rebuilt against this version.
* SettingsPageRegistry now derives from QObject, which changes its size and layout and gives it a vtable. Clients must be rebuilt against this version.
* AppearanceManager no longer throws std::invalid_argument for duplicate or unknown Theme names, and its constructor takes a LoggerPtr before the parent.
* aide::Theme no longer has a QPalette. Declare colorScheme and set colour token overrides in colors instead.
* **toolwindows:** ToolWindowManagerInterface gains the pure virtual moveTo(), addTitleAction() and optionsMenu(); implementations outside aIDE must add them.
* ActionRegistryInterface gains the pure virtual unregisterAction(); classes that implement the interface must implement it.
* or BREAKING-CHANGE: (Conventional Commits).
* **help:** SettingsPage gains the virtual method helpTopicId(), which changes its v-table layout. Client code compiles unchanged, but clients linking aIDE as a shared library must rebuild against this version.
* **notifications:** aide::Notification (aide/include/aide/notification.hpp) now declares Q_DECLARE_METATYPE(aide::Notification), changing the public header's ABI surface for downstream consumers.
* ActionRegistryInterface gains a new pure-virtual menus() accessor (mirroring the existing actions() accessor), needed so KeyMapTreeModel can resolve a group node's QMenu title. Any existing implementation of ActionRegistryInterface must add this method to keep compiling.
* Qt5 is no longer supported. Consumers must build against Qt 6.5 or newer.
* consumers must update includes from <aide/loggerfactory.hpp> to <aide/logger/loggerfactory.hpp> and from <aide/log_helper_macros.hpp> to <aide/logger/log_helper_macros.hpp>.
* **settings:** SettingsPage::matches(const QString&) is inserted as a new virtual method ahead of reset()/apply() in the vtable, shifting the slot index of every virtual member declared after it. Consumer binaries linking against a prebuilt aIDE that subclass SettingsPage must be recompiled against this header; mixing old and new binaries is an ABI break, not just a source-compatible addition.
* SettingsPageRegistry is no longer a static singleton. It is now an instance owned by ApplicationBuilder; access it via Application::settingsPageRegistry(). The static addPage()/settingsPages() methods and deleteAllPages() have been removed.

### Features

* a Theme can override metric Design Tokens ([f821ce3](https://github.com/mrpilot2/aide/commit/f821ce335a43eb034402705ba5baf720799f92f7)), closes [#217](https://github.com/mrpilot2/aide/issues/217)
* add a read-only Plugins settings page ([5b61030](https://github.com/mrpilot2/aide/commit/5b61030aed71f8096c0def6e32d555900985d1fb)), closes [#326](https://github.com/mrpilot2/aide/issues/326)
* add actions, separators and submenus to existing menus ([a729cc5](https://github.com/mrpilot2/aide/commit/a729cc526bd343737f299a28ebe518af4eb481d6))
* add Close Checks that can keep the application open ([ed51ff9](https://github.com/mrpilot2/aide/commit/ed51ff914aa8a5f4f76ba2e4574360cc5e4dd2b0)), closes [#314](https://github.com/mrpilot2/aide/issues/314)
* add opt-in "Show Log in File Manager" Help-menu action ([9013ec5](https://github.com/mrpilot2/aide/commit/9013ec5817f599ad124fdfdf139dd059b65fd320))
* add the demo's Plugin SDK and the Sample plugin ([89f267e](https://github.com/mrpilot2/aide/commit/89f267e1cbc14bb274e58139177c9c758a1e4fe8)), closes [#332](https://github.com/mrpilot2/aide/issues/332)
* add the demo's Sample Companion plugin ([1102284](https://github.com/mrpilot2/aide/commit/110228440f813af972d4ce593e2c54558fb4e045)), closes [#333](https://github.com/mrpilot2/aide/issues/333)
* add the headless aide::CoreApplication for command-line tools ([38e0c59](https://github.com/mrpilot2/aide/commit/38e0c596e1fb5300cae223c4f7ce63532b330041)), closes [#393](https://github.com/mrpilot2/aide/issues/393)
* add the Plugin SDK and the Plugin API Version ([5a6b2fa](https://github.com/mrpilot2/aide/commit/5a6b2fa97e2bd9a863832c3b8279c23e2df4eb41)), closes [#317](https://github.com/mrpilot2/aide/issues/317)
* add the Plugin Test Host and aide_add_plugin_test() ([0abe943](https://github.com/mrpilot2/aide/commit/0abe943f699f291650bf732104579bcdd81f36e5)), closes [#331](https://github.com/mrpilot2/aide/issues/331)
* **appearance:** add AppearanceManager, themes, icon integration, and settings page ([f05e27e](https://github.com/mrpilot2/aide/commit/f05e27ebb2e80a048bc59a587e356e25a4789ecf))
* **appearance:** add AppearancePage settings page ([6a09ed7](https://github.com/mrpilot2/aide/commit/6a09ed733a41f9f9143b53f7f08cb0d4045117fd))
* **appearance:** add icon integration and MainWindow icon refresh ([91dcb2c](https://github.com/mrpilot2/aide/commit/91dcb2c183c25be2f668bb9476a98c395786c6ac))
* **appearance:** add Theme struct and AppearanceManager core ([fe09f28](https://github.com/mrpilot2/aide/commit/fe09f28116aa0d1e2a9e5dc62d60b0527112d7d0))
* **appearance:** react to OS dark/light mode changes at runtime ([a64d27a](https://github.com/mrpilot2/aide/commit/a64d27ac7befa18e50b7d3ed2a7897f40cd4ea26))
* **appearance:** update demo app to use instance-based appearance and settings APIs ([c89cb83](https://github.com/mrpilot2/aide/commit/c89cb83a00be0988a9ab4711f554a7dd7d057b2a))
* **appearance:** wire AppearanceManager into ApplicationBuilder and Application ([bc751e0](https://github.com/mrpilot2/aide/commit/bc751e0bb9c4fbb155b1edf50cdfdf528de52a34))
* apply calm design system with readable data font ([10909a9](https://github.com/mrpilot2/aide/commit/10909a91918f1db3745ef0093a56092cdaabe1dc))
* **build:** add the optional Tool Windows build component ([5d1958e](https://github.com/mrpilot2/aide/commit/5d1958e9a796fe3cfa407342a86093a149959940)), closes [#228](https://github.com/mrpilot2/aide/issues/228)
* client QSS applied on top of aIDE's style sheet ([0c2890c](https://github.com/mrpilot2/aide/commit/0c2890c4fb093f5cd7082bef27fd7078e1449b28)), closes [#220](https://github.com/mrpilot2/aide/issues/220)
* Client Tokens ([6dcf49f](https://github.com/mrpilot2/aide/commit/6dcf49f3274ee5335a165c16e5f7fc2393c4310b)), closes [#219](https://github.com/mrpilot2/aide/issues/219)
* **config:** add ApplicationConfig feature toggles and gated Full Screen action ([e5aa07b](https://github.com/mrpilot2/aide/commit/e5aa07ba5180aa5b07bc725d25db34aeff94ea56)), closes [#113](https://github.com/mrpilot2/aide/issues/113) [#114](https://github.com/mrpilot2/aide/issues/114) [#115](https://github.com/mrpilot2/aide/issues/115)
* **demo:** add "Got it" tooltip controls to the notification launcher ([6733391](https://github.com/mrpilot2/aide/commit/6733391a46a23f8aa19f212319744e1398a6aa5c))
* **demo:** add a dummy Project Tool Window ([1f8fd3f](https://github.com/mrpilot2/aide/commit/1f8fd3f326c9c4efe3827505ff00f8ba2add30fc)), closes [#229](https://github.com/mrpilot2/aide/issues/229)
* **demo:** add dialog banner controls to the notification launcher ([ee3e3a9](https://github.com/mrpilot2/aide/commit/ee3e3a9c4551d20e84f46f2e92b4beacae9a5c18))
* **demo:** add editor banner controls to the notification launcher ([c904f0a](https://github.com/mrpilot2/aide/commit/c904f0a10f121fec8fa907756970e01a441d1e68))
* **demo:** add Notifications launcher dialog with balloon controls ([625dcfd](https://github.com/mrpilot2/aide/commit/625dcfd3a0fd29d0d9fe2f0a28b61187d93efdea)), closes [#164](https://github.com/mrpilot2/aide/issues/164)
* **demo:** demo End-User Help site and help coverage test ([9ac0a14](https://github.com/mrpilot2/aide/commit/9ac0a14ea41cf91997d13a31c3a0ae5f2f9f095b)), closes [#201](https://github.com/mrpilot2/aide/issues/201)
* **demo:** give the Project Tool Window a Help Topic ([e9958d3](https://github.com/mrpilot2/aide/commit/e9958d363ff9e3480ca1f809dcd6bf4428114e02))
* **demo:** give the Project Tool Window an icon ([aa64a07](https://github.com/mrpilot2/aide/commit/aa64a07c43b8bbad8658809d7227df6f4603d751))
* **demo:** preview Report Bug tickets instead of filing real ones ([70151ee](https://github.com/mrpilot2/aide/commit/70151ee45adc5dca8d8c2a6cc17658a70797137a)), closes [#139](https://github.com/mrpilot2/aide/issues/139)
* **demo:** ship a distinct icon set for the Demo Blue theme ([d93f5ee](https://github.com/mrpilot2/aide/commit/d93f5eed83939e03a36ca8398975c44ce2653840))
* **demo:** show the Log Tool Window at the bottom ([48691e6](https://github.com/mrpilot2/aide/commit/48691e63156f233f69bb601f6bc64fb504e2a909))
* **demo:** show the Notifications Tool Window on the right ([ea1e3d6](https://github.com/mrpilot2/aide/commit/ea1e3d6aaf9c55fc4a32c7f3399298fddc0a04a0))
* **demo:** translate Report Bug preview dialog strings ([0fa4146](https://github.com/mrpilot2/aide/commit/0fa4146b1f04ed937b39591f457fb812a9aabafd))
* drag Tool Windows by their title bar onto the six places ([e3a0e84](https://github.com/mrpilot2/aide/commit/e3a0e84c686e94e330bf71b13acf2ea2efdafa50)), closes [#232](https://github.com/mrpilot2/aide/issues/232)
* embed the third-party licenses page as a Qt resource ([a8b43a9](https://github.com/mrpilot2/aide/commit/a8b43a9be284d1097cf3fdc19f7ea05ccc97f78f)), closes [#401](https://github.com/mrpilot2/aide/issues/401)
* enable and disable plugins on the Plugins page ([493abe4](https://github.com/mrpilot2/aide/commit/493abe4741ce0725203d95d1cba9cd09132a9ed3)), closes [#327](https://github.com/mrpilot2/aide/issues/327)
* exact file manager naming on Windows, macOS, and Linux ([4b31868](https://github.com/mrpilot2/aide/commit/4b3186876df197300c1f614ecb385b9df27805f0))
* export public aIDE classes from the shared libraries ([116f3ea](https://github.com/mrpilot2/aide/commit/116f3eaa05950475a218aab00336b8f11110cf3f)), closes [#310](https://github.com/mrpilot2/aide/issues/310)
* expose resolved log file path from LoggerFactory ([c1a31a6](https://github.com/mrpilot2/aide/commit/c1a31a6ce5e5fe9bb6b17e6403a37bc47f4020bd)), closes [#129](https://github.com/mrpilot2/aide/issues/129)
* **gui:** add aIDE-owned notification log view with wired settings link ([e3c33d5](https://github.com/mrpilot2/aide/commit/e3c33d52850ab19200f7cc40006e95fdf9760d8b))
* **gui:** widen MainWindowInterface with addBanner/removeBanner ([9ed38dd](https://github.com/mrpilot2/aide/commit/9ed38dd1e831ac564a8672f3600c3f2ae27e3841))
* **help:** add gated Report Bug in aIDE action ([e0a2ac4](https://github.com/mrpilot2/aide/commit/e0a2ac4f6610d2172d27b64f367073cc726c8ac7))
* **help:** add Help Contents action to the Help menu ([40d28bb](https://github.com/mrpilot2/aide/commit/40d28bb8f3f1b414454b8b76c9fea760a57ac594)), closes [#196](https://github.com/mrpilot2/aide/issues/196)
* **help:** add HelpTopicId, help configuration and Application help entry points ([ba2dff1](https://github.com/mrpilot2/aide/commit/ba2dff1e23ffbb9679e2aa07fc8ed03dad7e5ef1)), closes [#194](https://github.com/mrpilot2/aide/issues/194)
* **help:** Context Help inside the settings dialog ([adafdea](https://github.com/mrpilot2/aide/commit/adafdea441aeb24cdc30aa347b700c0bc1b44919)), closes [#198](https://github.com/mrpilot2/aide/issues/198)
* **help:** declareHelpTopic and Application::declaredHelpTopics() ([06265f6](https://github.com/mrpilot2/aide/commit/06265f601a4877a2d5d89fba8b7990225ad89300)), closes [#199](https://github.com/mrpilot2/aide/issues/199)
* **help:** let consumers override the Report Bug launcher ([53fa838](https://github.com/mrpilot2/aide/commit/53fa8387c6a9ecbd3afaf6445dc94257fa21c9e7))
* **help:** settings pages declare Help Topics; settings dialog Help button ([2cb1e25](https://github.com/mrpilot2/aide/commit/2cb1e25935ac8beb9a2d761a3b08aa492fe9c2b5))
* **help:** ship End-User Help pages for the built-in Help Topics ([cbb1d39](https://github.com/mrpilot2/aide/commit/cbb1d392bac2c7fc386c6534871519edffb8d7c7)), closes [#200](https://github.com/mrpilot2/aide/issues/200)
* **help:** widget Help Topics and the Context Help action ([1ccebee](https://github.com/mrpilot2/aide/commit/1ccebee47d265e792b2bdac75cd7da575c3eebcc)), closes [#197](https://github.com/mrpilot2/aide/issues/197)
* host the central widget in an ADS dock manager with Tool Windows ([cd5fc1e](https://github.com/mrpilot2/aide/commit/cd5fc1ef5bd0f82a436cd65cca1e0ad3683ef3a0)), closes [#228](https://github.com/mrpilot2/aide/issues/228)
* **i18n:** finish German translation and add top 5 world languages ([c770b73](https://github.com/mrpilot2/aide/commit/c770b7346a0c251a6c158cba939507ff5b22e69b))
* **i18n:** finish unfinished translations for notification system ([49aab35](https://github.com/mrpilot2/aide/commit/49aab358ea8a14981f1220b11aa2d631ce0b8044))
* **i18n:** translate "Show Log in %1" for the file manager action ([d9a393b](https://github.com/mrpilot2/aide/commit/d9a393b78df55fc8f514b68c39a7afc7f2ac5ddd))
* **i18n:** translate the Context Help action ([8d46c49](https://github.com/mrpilot2/aide/commit/8d46c49c26ad0387648e0b5b2b0900fba8c43038))
* **i18n:** translate the Help Contents action ([e7e333f](https://github.com/mrpilot2/aide/commit/e7e333fd6d53f360a3a68c900e9de9b16e227c0e))
* let a Plugin SDK declare the packages it depends on ([b0ed986](https://github.com/mrpilot2/aide/commit/b0ed9866227146c8cd4856cc453e3b3e4ed0c2b9)), closes [#349](https://github.com/mrpilot2/aide/issues/349)
* let plugins add actions, menus and Tool Windows ([245ecee](https://github.com/mrpilot2/aide/commit/245eceeef989b42e78b8e42fe71dbb5f4349fd42))
* let plugins add settings pages, notifications and appearance ([6094d4c](https://github.com/mrpilot2/aide/commit/6094d4c65e5ccc8570d81bd31fec0dbc0ce0c0fc))
* let plugins bring their own shared libraries ([06e7c72](https://github.com/mrpilot2/aide/commit/06e7c72feae6101da6f5da2a028badbbd48875b6)), closes [#320](https://github.com/mrpilot2/aide/issues/320)
* let plugins declare dependencies and start in dependency order ([a5f9c8c](https://github.com/mrpilot2/aide/commit/a5f9c8c2065ec4b10b01d96bf825dcb052336704)), closes [#325](https://github.com/mrpilot2/aide/issues/325)
* let plugins declare Help Topics on their own help site ([13b622a](https://github.com/mrpilot2/aide/commit/13b622af69d211a1ac46ee04ad6f43c9046a1bda)), closes [#330](https://github.com/mrpilot2/aide/issues/330)
* let plugins register Close Checks ([b6109c4](https://github.com/mrpilot2/aide/commit/b6109c4231b6689c7f8ebd637996d7abeec4ffb9))
* let the Central Widget Plugin set the central widget ([d6d8f64](https://github.com/mrpilot2/aide/commit/d6d8f641c3e84b6eb4d463ee0e54a14e831f6ca3))
* let the client and plugins publish and find Services ([a4ce29b](https://github.com/mrpilot2/aide/commit/a4ce29bc4c28d006098d695b91f59832d1d2edfc)), closes [#324](https://github.com/mrpilot2/aide/issues/324)
* let the client configure which plugins run and read their states ([4232740](https://github.com/mrpilot2/aide/commit/4232740a73f839f51d742a8f0e26983c3c6a86cd))
* load and run plugins from Install Locations ([e05a38c](https://github.com/mrpilot2/aide/commit/e05a38ca358610733f263519be17b9fb7cd44f47)), closes [#315](https://github.com/mrpilot2/aide/issues/315)
* **logger:** add a Qt spdlog sink that buffers records for the GUI ([f79b251](https://github.com/mrpilot2/aide/commit/f79b2510acfac9adc1b478feaef8aa0b6eaef3b6)), closes [#227](https://github.com/mrpilot2/aide/issues/227)
* **notifications:** add "Got it" one-shot onboarding tooltip ([f56b3cb](https://github.com/mrpilot2/aide/commit/f56b3cbba7fd37a89d906cde0dd9f1e3e2b04feb))
* **notifications:** add AideDialog base with dialog banner slot ([647d570](https://github.com/mrpilot2/aide/commit/647d5703b36321ab91de54699307c9760e99c220)), closes [#151](https://github.com/mrpilot2/aide/issues/151)
* **notifications:** add Banner widget and editor mount ([a83a8c0](https://github.com/mrpilot2/aide/commit/a83a8c07aa3feda006fc43de7ba8c0baf81e684b))
* **notifications:** add core notification model & manager ([5b4ed9f](https://github.com/mrpilot2/aide/commit/5b4ed9fd77539df4d342b3be175e7215529e2d03))
* **notifications:** add notification balloon widget + global placement ([880e5b8](https://github.com/mrpilot2/aide/commit/880e5b8f53b86f1d7f8c06ac6705d42623695695))
* **notifications:** add notification settings page ([0254c03](https://github.com/mrpilot2/aide/commit/0254c03955e8012e6eceb65146e465cbd2d3c32c))
* **notifications:** add notification-view widget ([c07750d](https://github.com/mrpilot2/aide/commit/c07750d0f1914a71c64cf40e4baef31a8e04c433))
* **notifications:** add severity icons + severityColor accessor ([039ee32](https://github.com/mrpilot2/aide/commit/039ee32c719907fa6e7ff04ba89ac2f0fd653015)), closes [#157](https://github.com/mrpilot2/aide/issues/157)
* recover from plugin crashes and start without plugins ([e683a50](https://github.com/mrpilot2/aide/commit/e683a507667c2b7b25b06719c3dc30fc2672b93f)), closes [#328](https://github.com/mrpilot2/aide/issues/328)
* refuse plugins built for a different aIDE, Qt or toolchain ([556f681](https://github.com/mrpilot2/aide/commit/556f681aa79a0e38696e6e45e99c26de56530129)), closes [#316](https://github.com/mrpilot2/aide/issues/316)
* register appearance through ApplicationBuilder before the first apply ([c936fd0](https://github.com/mrpilot2/aide/commit/c936fd0b0b7fe8b44e98b31812879a02890330d7)), closes [#221](https://github.com/mrpilot2/aide/issues/221)
* register Tool Windows with the Tool Window Manager ([6ca0e65](https://github.com/mrpilot2/aide/commit/6ca0e65276dd6ae92546e4e517b72442e1c5b374)), closes [#229](https://github.com/mrpilot2/aide/issues/229)
* remember the plugins settings page's splitter position ([14ed4e3](https://github.com/mrpilot2/aide/commit/14ed4e39443760f8b9e94e129275e0bb92de290f))
* remove Notification Groups, Themes, Client Tokens and style sheets ([720cea8](https://github.com/mrpilot2/aide/commit/720cea86311c57c0c49287a0a79b337da69b75c4))
* remove settings pages while the Settings dialog is open ([7cc529c](https://github.com/mrpilot2/aide/commit/7cc529c5591781ad77c43fd91d83d980d77218bf))
* require Qt 6.5+, drop Qt5 support ([6a11be3](https://github.com/mrpilot2/aide/commit/6a11be334c75da6d75f7eebbd286b5c4f71ef278))
* **settings:** add magnifying-glass history dropdown to search field ([313805a](https://github.com/mrpilot2/aide/commit/313805ad3433aa68ff9fa9b290106d3c34f86fae))
* **settings:** add search field and route pattern to core ([a5a4623](https://github.com/mrpilot2/aide/commit/a5a4623183b24086fd4a682dcd841bbb4d993e73))
* **settings:** also gray out non-text controls on the selected page ([762ce4e](https://github.com/mrpilot2/aide/commit/762ce4e189d524ba5e65546848a54fc6fab2462c))
* **settings:** auto-select best-matching page as the user types ([4f6db34](https://github.com/mrpilot2/aide/commit/4f6db3458c59cd9875aea428a667309a32535212))
* **settings:** clear page highlight when a control is edited ([467332b](https://github.com/mrpilot2/aide/commit/467332bf693fc33a43eb3c139cc9ab58d9ca0c65))
* **settings:** filter settings tree by page content ([1406df4](https://github.com/mrpilot2/aide/commit/1406df45849f5a6577f939b98fc4a0aec912c234))
* **settings:** filter settings tree by page name ([f547c0c](https://github.com/mrpilot2/aide/commit/f547c0cfe509a5e1198a461d079d958f09e6790f))
* **settings:** gray out every non-matching widget by traversal ([e01c053](https://github.com/mrpilot2/aide/commit/e01c053bab3343884b9067459fa0f967f9775246))
* **settings:** gray out non-matching content on the selected page ([4142a5c](https://github.com/mrpilot2/aide/commit/4142a5cf307b2bf9fda2b1c13a0ffd880afd6358))
* **settings:** highlight matching GUI elements on settings page ([1c7961c](https://github.com/mrpilot2/aide/commit/1c7961c8b7badbbba2642931423721505317833f))
* **settings:** match search tree by independent words (OR) ([ad11697](https://github.com/mrpilot2/aide/commit/ad11697c237d1d3d44b05067228879d487b64727))
* **settings:** persist and commit settings-dialog search history ([8d8729e](https://github.com/mrpilot2/aide/commit/8d8729ed3d2d39879124a685b6cbfae0bde7b375))
* **settings:** pin the current settings page while it still matches ([cc0cdd4](https://github.com/mrpilot2/aide/commit/cc0cdd497a02ce8b93c373499ec0cbbf7a842ce7))
* Theme is a Color Scheme plus colour Design Tokens ([ce91076](https://github.com/mrpilot2/aide/commit/ce910767a329f5ecf093a082e1878a65e9fe4519)), closes [#216](https://github.com/mrpilot2/aide/issues/216)
* **toolwindows:** add a Tool Windows section to the Appearance page ([6e46698](https://github.com/mrpilot2/aide/commit/6e46698673cd89a4de537de12a46dda5c7763204))
* **toolwindows:** add place() and moveTo(id, place) on a public place type ([cda7b4a](https://github.com/mrpilot2/aide/commit/cda7b4a3a4d81d5f232fe089391fc627f67b5836))
* **toolwindows:** add Resize and Maximize Tool Window ([b5cc927](https://github.com/mrpilot2/aide/commit/b5cc92745db36accbfd7b58fa84cc431666ec414))
* **toolwindows:** add the built-in Log Tool Window ([b9b39bf](https://github.com/mrpilot2/aide/commit/b9b39bf9cfb9ca19f79213018ff9976dff164859))
* **toolwindows:** add the built-in Notifications Tool Window ([89cd4a2](https://github.com/mrpilot2/aide/commit/89cd4a29605fac4e643a1e03660dfe95507bd0c7))
* **toolwindows:** add the options menu, title actions, Move To and Help ([4d92cee](https://github.com/mrpilot2/aide/commit/4d92cee8b2d573a561e8df9b182af13b633905fc)), closes [#231](https://github.com/mrpilot2/aide/issues/231)
* **toolwindows:** add the Window menu with Active Tool Window commands ([4b709f7](https://github.com/mrpilot2/aide/commit/4b709f76881864436065854eb5e7ecbee3d74358)), closes [#235](https://github.com/mrpilot2/aide/issues/235)
* **toolwindows:** add Tool Window Bars around the docking area ([6cbcc7b](https://github.com/mrpilot2/aide/commit/6cbcc7b3cfff9d1cd2e7f12dca1786b8c5db7fa8))
* **toolwindows:** add View Mode submenus to the options menu and Window menu ([5b684dd](https://github.com/mrpilot2/aide/commit/5b684ddda040e570da8ec762f283519a57ac47a2))
* **toolwindows:** give the Log Tool Window an icon and level colors ([4b07ff8](https://github.com/mrpilot2/aide/commit/4b07ff8761c4606c18704ae3b6a6ae12d9b7ab75))
* **toolwindows:** give the Notifications Tool Window a bell icon ([1da6fea](https://github.com/mrpilot2/aide/commit/1da6fead5c063cd0f9c947ce917c75371ea95ccb))
* **toolwindows:** keep a Tool Window's View Mode across restarts ([727e5a0](https://github.com/mrpilot2/aide/commit/727e5a05dfd240f1d1682e0461e63eb7b8ab9427))
* **toolwindows:** make the tool window bar buttons flat and centered ([d1e8f22](https://github.com/mrpilot2/aide/commit/d1e8f22ece8e2bc3d26cfb38e74b75a1d642186a))
* **toolwindows:** present Tool Windows in their View Mode ([2c82922](https://github.com/mrpilot2/aide/commit/2c829227f87b2ff9c89f5ee2a4424443e9a5ef52))
* **toolwindows:** register each saved layout's entries in the Keymap ([21e5148](https://github.com/mrpilot2/aide/commit/21e514802a85458dee7a35bbe9679c9416d519ce))
* **toolwindows:** remove Tool Windows from their bar and add More Tool Windows ([adb8176](https://github.com/mrpilot2/aide/commit/adb81765924b8ae1bdb0da0b175b976b4c89f53d)), closes [#234](https://github.com/mrpilot2/aide/issues/234)
* **toolwindows:** save and apply named Tool Window Layouts ([f4e0dd3](https://github.com/mrpilot2/aide/commit/f4e0dd3da60976e4a5b6cae1c857e9c3b566b8bc))
* **toolwindows:** save and restore the Tool Window arrangement ([0e892be](https://github.com/mrpilot2/aide/commit/0e892be35cb5f271bf95733b026d263d893cd360)), closes [#233](https://github.com/mrpilot2/aide/issues/233)
* **toolwindows:** save the arrangement and window geometry shortly after each change ([1bba98a](https://github.com/mrpilot2/aide/commit/1bba98a6e01873d0467fe9d7761711bd8b812325))
* **toolwindows:** show larger icons on the tool window bars only ([d8acdfc](https://github.com/mrpilot2/aide/commit/d8acdfcc81edb6e18894efb505b978e1fe6e58a3))
* translate plugins with translations compiled into them ([62fc636](https://github.com/mrpilot2/aide/commit/62fc636e63518f37f79b4abcc92532f4d42d3845)), closes [#329](https://github.com/mrpilot2/aide/issues/329)
* translate settings-page group tree and keymap tree labels ([4d03158](https://github.com/mrpilot2/aide/commit/4d031589c5e13eb16b0c7a4e994b49b2894094ef)), closes [#120](https://github.com/mrpilot2/aide/issues/120)
* unregister actions from the ActionRegistry ([1733c4d](https://github.com/mrpilot2/aide/commit/1733c4d701214eca5212dd10e3eb612eb16a23be))
* validate every field of the Plugin Descriptor ([e16ded5](https://github.com/mrpilot2/aide/commit/e16ded526272f4dacde8e908fc270eae7eef264c))
* **widgets:** add AideGroupBox titled-separator group box ([5b86f79](https://github.com/mrpilot2/aide/commit/5b86f79c97ac5f8189830d2192cb49ac9dad01a6))


### Bug Fixes

* address cppcheck findings in the demo and Sample plugin tests ([e61f3fc](https://github.com/mrpilot2/aide/commit/e61f3fc6d7595c1692112e1ae3fec74ace2623b6))
* address the review of plugin Close Checks ([399aef1](https://github.com/mrpilot2/aide/commit/399aef1c33540fc45fbd746c631d51207d7179a9))
* address the review of plugin crash recovery ([9b5fb6c](https://github.com/mrpilot2/aide/commit/9b5fb6cbeaf895127a062c88948203f802480bd8))
* address the review of Plugin Dependencies ([b7b85fa](https://github.com/mrpilot2/aide/commit/b7b85fa3b18d28e860fc922172ec939845e31517))
* address the review of plugin Help Topics ([875a9e7](https://github.com/mrpilot2/aide/commit/875a9e7c4296c39b04a964960ba501b6dbfb615e))
* address the review of plugin settings pages, notifications and appearance ([8c6aa5a](https://github.com/mrpilot2/aide/commit/8c6aa5aea6d3e0f8eb21c6151b4732d5f44c1c05)), closes [#322](https://github.com/mrpilot2/aide/issues/322)
* address the review of plugin translations ([72413f2](https://github.com/mrpilot2/aide/commit/72413f26061231ae5e858b11a6be8ef0d56c9a0e))
* address the review of runtime plugin enabling ([fb270b5](https://github.com/mrpilot2/aide/commit/fb270b52e24736ef82ed05f5e3a1040ee73490da))
* address the review of Services ([bcd506a](https://github.com/mrpilot2/aide/commit/bcd506ac4a45644ac7e07a1336d6071c7e51bff9)), closes [#324](https://github.com/mrpilot2/aide/issues/324)
* address the review of the demo's Plugin SDK and Sample plugin ([ee10042](https://github.com/mrpilot2/aide/commit/ee10042d3d2bbf10719282734ac2a201b5ed0ff8))
* address the review of the Plugin Context ([046f096](https://github.com/mrpilot2/aide/commit/046f0967b67578c8206129b306aa1848ece678e2)), closes [#321](https://github.com/mrpilot2/aide/issues/321)
* address the review of the plugin detail pane's layout ([6a35193](https://github.com/mrpilot2/aide/commit/6a35193d24cee36fc4249ded0ea012e554441839))
* address the review of the plugin library loading ([e74b4bd](https://github.com/mrpilot2/aide/commit/e74b4bd3835cb61b2cf4b5ffef4fa743a3cbd5af)), closes [#320](https://github.com/mrpilot2/aide/issues/320)
* address the review of the Plugin SDK's DEPENDENCIES ([f537cbd](https://github.com/mrpilot2/aide/commit/f537cbd7a35ba416ff03bca66cdf6bd4b125b755))
* address the review of the Plugin Test Host ([09d50c7](https://github.com/mrpilot2/aide/commit/09d50c74ff330a896e4ae9d1b55e4c6e2b88730e))
* address the review of the Plugins settings page ([56a4890](https://github.com/mrpilot2/aide/commit/56a48909eed331b3c3ace97b1df8290546cd67fe)), closes [#326](https://github.com/mrpilot2/aide/issues/326)
* address the review of the Sample Companion plugin ([cd6ce24](https://github.com/mrpilot2/aide/commit/cd6ce24dca101977b1652177e78384cc88a6da14))
* **appearance:** honor persisted theme registered after construction ([48e0c3c](https://github.com/mrpilot2/aide/commit/48e0c3c583411cf803709dba798b922edd4362a9))
* **appearance:** initialize icon_themes resource so menu icons render ([1eed0a9](https://github.com/mrpilot2/aide/commit/1eed0a96304a2d894573fcf811b35ca4dc55945e))
* **appearance:** keep built-in icon path searchable for consumer themes ([b638981](https://github.com/mrpilot2/aide/commit/b638981acf6cfbbbee363c90bfc8d52e521516d0))
* **appearance:** own icon_themes resource in AideCore so installed lib resolves icons ([d8c6fe8](https://github.com/mrpilot2/aide/commit/d8c6fe8346b5a57e6ca302249e277c7e465d7c04))
* **appearance:** preserve platform icon paths and fallback so window decorations render ([5bbbc1a](https://github.com/mrpilot2/aide/commit/5bbbc1aa1a6c787ae4c286fab942694ebe4b10c9))
* **appearance:** satisfy newly-enabled clang-tidy checks ([8eb085a](https://github.com/mrpilot2/aide/commit/8eb085a6ace155a85bd81f5e674dd96adf6ebefb))
* block standard locations via file collision, not permission bits ([1de0992](https://github.com/mrpilot2/aide/commit/1de09926b38bcae55cbd79fb8dd8963e7a8e18e0))
* build crash markers on MSVC and run the installed crash host ([bed878e](https://github.com/mrpilot2/aide/commit/bed878e1a9d4b02310d0bd93167d28178f620008))
* **build:** apply _FORTIFY_SOURCE only to optimized configurations ([62de142](https://github.com/mrpilot2/aide/commit/62de14224fe7e203c75728541288060781d2ba0c))
* **build:** copy the ADS DLL next to the executables on Windows ([547e2d1](https://github.com/mrpilot2/aide/commit/547e2d153600da6b4571e99786e7ea5b60bcfe53))
* **build:** let consumers of an installed shared aIDE link ADS ([e5aa0a8](https://github.com/mrpilot2/aide/commit/e5aa0a8dd10fc8237e038817c25860c532346088))
* **build:** resolve the git hash when building from a linked worktree ([43800f5](https://github.com/mrpilot2/aide/commit/43800f52f91789e7bc66645eb21e6257866bbd4d))
* **ci-static:** suppress cppcheck false positive in balloon host test ([b2af991](https://github.com/mrpilot2/aide/commit/b2af991d166720b7b883173e81e6f82f36e9e303))
* **ci-static:** suppress cppcheck false positive in demo main ([c1c5112](https://github.com/mrpilot2/aide/commit/c1c5112b0cd3d5d60c12e2eab82fcfb1afa3e26d))
* **ci:** scope ccache key to matrix os/cmake in build_and_test ([3c95997](https://github.com/mrpilot2/aide/commit/3c959975b6759f4df1f50eb9f09e974d93f8cd75))
* **ci:** scope clang-format bot commit to hpp/cpp files ([4a7ac6b](https://github.com/mrpilot2/aide/commit/4a7ac6bafd9f2d0eb8e62722fb3022392455a62a))
* **ci:** scope license-check bot commit to 3rd-party-licenses.md ([efaf2de](https://github.com/mrpilot2/aide/commit/efaf2dee4894456f3cb0228906c81b820ecf6c8b))
* **clang-tidy:** report diagnostics in aIDE headers ([7114090](https://github.com/mrpilot2/aide/commit/7114090da4c413f6720e3953a717d5106d7a3a77)), closes [#270](https://github.com/mrpilot2/aide/issues/270)
* **clang-tidy:** resolve conflict between anonymous-namespace checks ([a99f2be](https://github.com/mrpilot2/aide/commit/a99f2bef77c1ad134fe603237ae64d777e63021d))
* **cmake:** correct malformed BUILD_LOCAL_INTERFACE generator expressions ([f15fa85](https://github.com/mrpilot2/aide/commit/f15fa85c1ff48437f8fdecbd518c792ef2a853ab))
* **cmake:** resolve dev license path via global property instead of relative guess ([724e332](https://github.com/mrpilot2/aide/commit/724e3324335970d0c0b7883e4009674b7e918a58))
* codeql warning empty block ([ee52ec6](https://github.com/mrpilot2/aide/commit/ee52ec6ee74caffdb3944e807b62bb15992db869))
* correct German layout strings and translate demo log entry ([95b085a](https://github.com/mrpilot2/aide/commit/95b085aa8c5ad83f988ed39552f3bc16a3fa9a11))
* **demo:** build standalone against an installed aIDE ([b907895](https://github.com/mrpilot2/aide/commit/b907895d9ce7f2d202f3ad0635d74f8bbca3265c))
* **demo:** name the action instead of a key sequence in the Project help ([50eae47](https://github.com/mrpilot2/aide/commit/50eae47157a2a150aeea6d1a32d4d6615dedf9e0))
* **demo:** resolve sanitizerdefaults.cpp relative to the CMakeLists.txt ([463765b](https://github.com/mrpilot2/aide/commit/463765b0d178d8ce2e1333befb734d2fdc63467a))
* **demo:** set text roles in Demo Blue palette so item views stay readable ([bb05db3](https://github.com/mrpilot2/aide/commit/bb05db33d3cc2c25c09052f0d8a2117d7a344167))
* **demo:** stop LeakSanitizer from hanging the demo app on exit ([630b9f1](https://github.com/mrpilot2/aide/commit/630b9f17648aef47e28da394a2e7dff41c48932d))
* demote noisy internal log lines from info/trace mismatch to trace ([88c8dca](https://github.com/mrpilot2/aide/commit/88c8dca41d636a132ca6e31c8b5f2bc1bf1ddb67))
* **docs:** move the Help chapter into the devdocs tree ([8a2a4d2](https://github.com/mrpilot2/aide/commit/8a2a4d2012e15d209d33fe7af27653e70e4079cb))
* drop an unused using-declaration in DockingCentralArea ([92ebc76](https://github.com/mrpilot2/aide/commit/92ebc76dcdfe65f7ac18c8fdfa80ded603ffb0a0))
* drop the plugin detail pane's Enabled check box and align it with the list ([aa13783](https://github.com/mrpilot2/aide/commit/aa137831f08aaf0b940abe269e67e297410a1ed1))
* export CrashRecoveryDialog ([a00dba4](https://github.com/mrpilot2/aide/commit/a00dba45676d3cec4633232d6f7fe1f6c76dc2bf))
* export PluginListModel and initialize the plugin snapshot ([eefc71c](https://github.com/mrpilot2/aide/commit/eefc71c4557314769a5791a782cabd436113eff6))
* give Context Help every platform Help Contents key by default ([c0e25aa](https://github.com/mrpilot2/aide/commit/c0e25aa08b53745ee64debc57cf22ed4f0edb01e))
* **gui:** export AideDialog's Q_OBJECT symbols from AideWidgets ([40e7d4c](https://github.com/mrpilot2/aide/commit/40e7d4cd4ea6189a0ad840a6ccb9d86433ff19ad))
* **gui:** fix GotItTooltip contrast and app-window attachment ([dead25b](https://github.com/mrpilot2/aide/commit/dead25b79ab1ee0af3ddeaa0edbc96703ba257ce))
* **gui:** hide notification log view until a consumer embeds it ([bce438a](https://github.com/mrpilot2/aide/commit/bce438ab3df8ae3ed719d648c76c031c6fb9e4bc))
* **gui:** stop pinning balloon/tooltip popups to Wayland's active window ([fd4d20b](https://github.com/mrpilot2/aide/commit/fd4d20b3d3b0d2c17ae81dc53dec7d236cece333))
* **help:** stop leaking log path in bug reports, drop broken OS prefill ([5f0be44](https://github.com/mrpilot2/aide/commit/5f0be44d7ce22f12a20a0182008ba0f9c2f50c87))
* ignore a Help Topic remap onto an empty id with a warning ([83e71cc](https://github.com/mrpilot2/aide/commit/83e71cc818ff92f3b699ebeb1c37b0211e55e1f6))
* initialize the members of a Close Check entry ([c7683b0](https://github.com/mrpilot2/aide/commit/c7683b06f845fa688423867d8d11a73575120dfe))
* keep clang-tidy out of included moc output ([657b667](https://github.com/mrpilot2/aide/commit/657b667829942f3d76bb358006399b0958bcada1))
* keep CrashMarkers cppcheck-clean ([1dcc2d8](https://github.com/mrpilot2/aide/commit/1dcc2d847378609711b909385ee22e3cce6fc987))
* keep exceptions inside the test plugin's destructor ([b1f750c](https://github.com/mrpilot2/aide/commit/b1f750c76a7d9ac7138a949bda766bc2672ddba1))
* keep removing plugin translations from throwing out of destructors ([528068e](https://github.com/mrpilot2/aide/commit/528068e1156da368dccd583c0a9bb1c02a79795b))
* keep the crash host's main() free of throwing calls ([7724703](https://github.com/mrpilot2/aide/commit/772470382c5d991c68c0a046575bf17e6337c941))
* keep the dependency test lambdas from tripping exception-escape on macOS ([4cd1022](https://github.com/mrpilot2/aide/commit/4cd102293472fec045ae910df0e2b3032cfae827))
* keep the plugin choice tests cppcheck-clean ([0bc7f52](https://github.com/mrpilot2/aide/commit/0bc7f52bd8cae023f51018341c103c92724a7b68))
* keep the plugin list tests independent of the locale and cppcheck-clean ([f71b22f](https://github.com/mrpilot2/aide/commit/f71b22f4c79cdc19b2d8ff3a7e16f3d90de29c0c))
* keep the PluginManager destructor from throwing ([a3acde9](https://github.com/mrpilot2/aide/commit/a3acde9dc61a9983d851f2501972803fa2d683af))
* keep the settings tree expanded and skip removed pages on Apply ([3211e72](https://github.com/mrpilot2/aide/commit/3211e7290df2b304f50ad8c9cca3eef8800d33c4))
* leave disabled plugins out of dependency cycles ([6a2ca77](https://github.com/mrpilot2/aide/commit/6a2ca77d03e40f85f1dd2bfe9d3017f5298d2075))
* let cppcheck analyze files that use Q_DECLARE_METATYPE ([5e24b65](https://github.com/mrpilot2/aide/commit/5e24b6582d0f9dbd185d893e5171f7a6fd252aa3))
* let tests of an installed Plugin Test Host find ADS ([7ea2b14](https://github.com/mrpilot2/aide/commit/7ea2b143a0e4aa6faf8541847d29996008a1a300))
* list notificationballoonplacement.hpp in AideGui's header set ([59e170d](https://github.com/mrpilot2/aide/commit/59e170d318c5295b283bf191798e4903b11c398a))
* logger macros on windows shared library ([18af4bd](https://github.com/mrpilot2/aide/commit/18af4bd66eb19ca8c20bd4150f38a2b79755057c))
* **logger:** avoid a braced argument that CI's cppcheck misreads ([f1195d2](https://github.com/mrpilot2/aide/commit/f1195d28ae4a30272a90ccd9da4b10db0fbffca5))
* **logger:** make the constructor with sinks explicit ([2dc3459](https://github.com/mrpilot2/aide/commit/2dc34597bb37c292767e0d4b251f3421a2d9257f))
* **logger:** reset AideLogger's spdlog registry in logger tests ([c1bad4c](https://github.com/mrpilot2/aide/commit/c1bad4c27c1e930e3c24a17e9460f839a057337d))
* **logger:** swap the macro logger through AideLogger's spdlog registry ([6bc739f](https://github.com/mrpilot2/aide/commit/6bc739feef06bee87eba7773813f01a510f72c8c))
* **mainwindow:** keep the window maximized when leaving full screen ([65d20b3](https://github.com/mrpilot2/aide/commit/65d20b3299f48d9efdcbc506a077b716d5fde24d))
* make the "no writable log location" tests actually isolate CacheLocation on Windows/macOS ([4e2a2d0](https://github.com/mrpilot2/aide/commit/4e2a2d00509015210f96162409277ca1e5f7b96b))
* make the plugin CMake helpers available in the build tree ([6499f4b](https://github.com/mrpilot2/aide/commit/6499f4b96a352c2c998057dd8b1c09861be163ed))
* **notifications:** anchor balloons to the app window, not the desktop ([07a79d4](https://github.com/mrpilot2/aide/commit/07a79d47412c799a7c5e72e911130cbb6da5b5ca))
* **notifications:** fix unreadable balloon text on dark theme ([c0bc873](https://github.com/mrpilot2/aide/commit/c0bc87300ed8e198420e364b3de170f231dbc0f0))
* **notifications:** use exact hex dark-theme background colors for Banner ([22315d4](https://github.com/mrpilot2/aide/commit/22315d47b7a1c7c0944c3e32ed09d6ce15e61c6b))
* **packaging:** load find_dependency before the package config uses it ([05b0bf1](https://github.com/mrpilot2/aide/commit/05b0bf1a5cf0df21a1f128c60a14ddd830a677e2))
* quit with floating Tool Windows and keep a Close Check's state ([da84adb](https://github.com/mrpilot2/aide/commit/da84adb0b406a472a4f0827ad8a5618c8fccb9b0))
* read the crash host's output on Windows ([9531bc3](https://github.com/mrpilot2/aide/commit/9531bc3e76412e8c8d3046d9fcf37f5857de9d07))
* remove the frame and margins around settings pages ([09a3bf1](https://github.com/mrpilot2/aide/commit/09a3bf1d19fead41eaef13b91074b688b68dcb6a))
* resolve clang-tidy 22 and cppcheck 2.22 findings ([eef01b5](https://github.com/mrpilot2/aide/commit/eef01b5fdd80512a0c100d80978958ad042f4fa9))
* save a pick of System made while the active Theme is removed ([fc9aff0](https://github.com/mrpilot2/aide/commit/fc9aff0fd390a601094f8128d2a97aa05f635613))
* **settings:** do not abort when filtering empties the page selection ([2930880](https://github.com/mrpilot2/aide/commit/2930880b60a390788c51d6e48273c160a0aa1f62))
* **settings:** keep the matched page shown when filtering drops the selection ([734a6f4](https://github.com/mrpilot2/aide/commit/734a6f434837820380fd41332a1016ae37c16e67))
* **settings:** open the unversionable settings in the default format ([66864a2](https://github.com/mrpilot2/aide/commit/66864a2e7fbc06e4622f57f5cb1c3b8ce901fc76))
* **settings:** refresh theme list each time the appearance page opens ([a3e268d](https://github.com/mrpilot2/aide/commit/a3e268da54e3555a044830751650844bb110d522))
* **settings:** select a single settings page and display it on auto-select ([a3964fa](https://github.com/mrpilot2/aide/commit/a3964fafb3ba60f7f706b51a03f84c49f14bedfd))
* **settings:** ship edit-find icon so search magnifier is visible ([f831a1a](https://github.com/mrpilot2/aide/commit/f831a1a8357d8c10769b6c5a01a056bd01654cf9))
* **settings:** show the auto-selected page widget instead of an empty panel ([04b8a27](https://github.com/mrpilot2/aide/commit/04b8a276e4902c75ed8ee97f4699d9da51f26e84))
* **settings:** stop double-free of settings page on dialog close ([12733e9](https://github.com/mrpilot2/aide/commit/12733e93924566efb6788454d1987850069cdb41))
* **settings:** stop infinite recursion crash when selecting a notification group ([b942d71](https://github.com/mrpilot2/aide/commit/b942d717d690957427cc96ec259053d09795f0f1))
* **settings:** tokenize search words without a static QRegularExpression ([e7e10c7](https://github.com/mrpilot2/aide/commit/e7e10c734bc24bd4cc6a7da24a0fc64d768ab6b1))
* **settings:** use Qt5-compatible findChildren overload ([6567b60](https://github.com/mrpilot2/aide/commit/6567b60580133fd786cd1687da4affc01eb12e10))
* **static-analysis:** raise begin/endFilterChange guard to Qt 6.10 ([ceb5a11](https://github.com/mrpilot2/aide/commit/ceb5a1139811fe39eac64c906dbbf86dbf989447))
* **static-analysis:** resolve dev build clang-tidy and cppcheck failures ([0e37ac2](https://github.com/mrpilot2/aide/commit/0e37ac25a697031566065bb5f5f1c5432ac156d0))
* **static-analysis:** use designated initializers and ranges algorithms ([e011ea8](https://github.com/mrpilot2/aide/commit/e011ea8c0578a4b51f437eeef7fa474edbf6de89))
* suppress the libc++ false positive in Registration::reset ([1f93b16](https://github.com/mrpilot2/aide/commit/1f93b1636f1162dc49fadf9fc98332b2604e8adb))
* take the demo by const reference in the Plugins page test ([4494ade](https://github.com/mrpilot2/aide/commit/4494adec34e564a25b057585638ac02fd465f4fe))
* **test:** find GotItTooltip via findChildren, not topLevelWidgets() ([374422e](https://github.com/mrpilot2/aide/commit/374422efbaa550984be1353fa47fcefc5cee4382))
* **test:** key MockSettings on HierarchicalId::name(), not the id itself ([59eae09](https://github.com/mrpilot2/aide/commit/59eae0998a422e34e1286f7862ca8500a70b63cf))
* **tests:** build mockurllauncher.cpp unconditionally ([780e15f](https://github.com/mrpilot2/aide/commit/780e15f7f777550ff0c0e08c9409098cb2d8294b))
* **tests:** default QT_QPA_PLATFORM to offscreen in test binaries ([22faeec](https://github.com/mrpilot2/aide/commit/22faeec5555814bd46192073c0d87c2bc19c2a63))
* **test:** silence clang 22's C2y warning for Catch2's __COUNTER__ ([ed50408](https://github.com/mrpilot2/aide/commit/ed50408bc5bc843f143fb853862f48fc8fc8f8aa))
* **tests:** register the coverage reset fixture under AIDE_ENABLE_COVERAGE ([afc7bf0](https://github.com/mrpilot2/aide/commit/afc7bf029edc22799f7fc09c9f65c96593c6e6af))
* **tests:** stop LSan exit-scan deadlock on plain ctest/binary runs ([5e7e6b4](https://github.com/mrpilot2/aide/commit/5e7e6b4d5f72060b00ce05fe4860d03346569fda))
* **toolwindows:** allow ignoring enableLogToolWindow's result ([abb43da](https://github.com/mrpilot2/aide/commit/abb43da040b901c88b368ea9c3309391a2921873))
* **toolwindows:** draw no menu indicator on title bar buttons ([137b1aa](https://github.com/mrpilot2/aide/commit/137b1aac81afc8bac7109e74cae3a2624af70e2c))
* **toolwindows:** drop unused ToolWindowLayouts using-declaration ([8793c05](https://github.com/mrpilot2/aide/commit/8793c05c227a3d88e17fdb8a3dda00d5e1bf3abf))
* **toolwindows:** drop unused ToolWindowSplit using-declaration ([f3e9811](https://github.com/mrpilot2/aide/commit/f3e98113db570f5709c660a9b656e93f0a273538))
* **toolwindows:** drop unused using-declarations in the drag controller ([07aa2fd](https://github.com/mrpilot2/aide/commit/07aa2fd9853b2a733d15c0f67d77e28786077b0d))
* **toolwindows:** end Maximize when a layout sets the size ([60250b7](https://github.com/mrpilot2/aide/commit/60250b71ed702fbeb2520548d7c3a34941ef7f3f))
* **toolwindows:** give ADS the focus controller Dock Unpinned needs ([5d9c13a](https://github.com/mrpilot2/aide/commit/5d9c13a5a706359c693d4b659e30056f90e6f2b6))
* **toolwindows:** guard map lookups on runtime paths ([dcea00a](https://github.com/mrpilot2/aide/commit/dcea00af4ede681ca325de4948eebe70aec9939e))
* **toolwindows:** hide the overlay pin button through an exported ADS flag ([2565c54](https://github.com/mrpilot2/aide/commit/2565c5437f52f1a4c631f8e576e753828702dfe1))
* **toolwindows:** init-capture lambda copies to satisfy libc++ exception-escape ([2aa1b65](https://github.com/mrpilot2/aide/commit/2aa1b654dc2812e3aa93492fcaa64a2f54c3f80c))
* **toolwindows:** keep a dragged Tool Window's place and size across restarts ([3cafeae](https://github.com/mrpilot2/aide/commit/3cafeae3c21cb69245672341b6b693d80eee7417))
* **toolwindows:** keep compact bar buttons square on every style ([8e60f4b](https://github.com/mrpilot2/aide/commit/8e60f4b048bc639cf17d743394b6e918006ce68a))
* **toolwindows:** keep the current View Mode checked without QActionGroup ([35df85c](https://github.com/mrpilot2/aide/commit/35df85c55a3b54e69cdbbf17e8b046f56b490374))
* **toolwindows:** keep the Tool Window Bars in sync with dragged Tool Windows ([22514d0](https://github.com/mrpilot2/aide/commit/22514d059fa85676c6626aa0a17e900e784b1b3d))
* **toolwindows:** report the shared Split size for hidden Tool Windows ([b09f4d5](https://github.com/mrpilot2/aide/commit/b09f4d5b2b2b79fca72182eec9bd058fff6a1099))
* **toolwindows:** satisfy clang-tidy and document Resize in View Modes ([5d448dc](https://github.com/mrpilot2/aide/commit/5d448dcfbd04fb6bec888b0694fd43281da3b148))
* **toolwindows:** split DockingToolWindowView::eventFilter below clang-tidy's complexity cap ([a5f555b](https://github.com/mrpilot2/aide/commit/a5f555b15e04d048a1f2cdfb1f5ee5a9b5173def))
* translate settings-page title and keymap root menu label ([7a23c1c](https://github.com/mrpilot2/aide/commit/7a23c1cedc86dc41438c0bedfe3f1f15bd5f1f7d))
* use string-based connect in KeyMapPageWidgetController test ([6e53eaa](https://github.com/mrpilot2/aide/commit/6e53eaa73c7e40ac427460b1c28a4e94bd2517bf))
* use the clang-tidy cache in tidy-changed.sh ([a6ea9e5](https://github.com/mrpilot2/aide/commit/a6ea9e59e2ca1a8cdf1e84c8872fbf57eb7cc95a))
* **widgets:** bind SearchFilterWidget's deferred-visibility timer to `this` ([6e8a2a9](https://github.com/mrpilot2/aide/commit/6e8a2a9c21225c271163b306be1069eed66de7c7))


### Code Refactoring

* move public logger headers into logger/ subdirectory ([2ca916e](https://github.com/mrpilot2/aide/commit/2ca916e2c9808e13c3d73dfaa2e334cd55d8bd18))
* SettingsPageRegistry instance-based API ([a90b171](https://github.com/mrpilot2/aide/commit/a90b1717d333d3a2b546fea97ccaafbc32f3d026))
* warnings instead of exceptions in the appearance API ([569e04c](https://github.com/mrpilot2/aide/commit/569e04c2b74d786f36d910ca22b2bcf0efd517e9)), closes [#218](https://github.com/mrpilot2/aide/issues/218)


### Continuous Integration

* recognise breaking-change subjects in the ABI compliance check ([2800290](https://github.com/mrpilot2/aide/commit/280029058d497021d687224d0632ec50e55848c7))

## [0.3.0](https://github.com/mrpilot2/aide/compare/v0.2.1...v0.3.0) (2023-06-03)


### Features

* **SearchLineEdit:** add highlight delegates ([7cbfb46](https://github.com/mrpilot2/aide/commit/7cbfb4675a06b98b00a05f3cb1689eda0de2bf07))
* **SearchLineEdit:** add options to match case and for regex ([a641aab](https://github.com/mrpilot2/aide/commit/a641aabc08fc726b7284f00ed5431af20ff0b1b8))
* **SearchLineEdit:** first useful implementation ([6d5bc8a](https://github.com/mrpilot2/aide/commit/6d5bc8ab0f638bf35d00996009fa29855ce16713))
* **SearchLineEdit:** gui settings might be null ([7eff1ff](https://github.com/mrpilot2/aide/commit/7eff1ff426d9858f1ed4bfec47399d13b17113d4))
* **SearchLineEdit:** save/load GUI state ([548cd19](https://github.com/mrpilot2/aide/commit/548cd19ba97e6a7b0c05034bd9c5f15e7e340600))
* **SearchLineEdit:** set visibility of widget after construction ([16cbff9](https://github.com/mrpilot2/aide/commit/16cbff9ec5f6f5973f5e365120380854b6ffb2eb))
* **SearchLineEdit:** wildcard matching not allowed for Qt &lt; 5.12 ([922ea32](https://github.com/mrpilot2/aide/commit/922ea32884436277f7f6260bf9b768b16246c929))


### Bug Fixes

* **about:** correct representation of build date ([d4a2d71](https://github.com/mrpilot2/aide/commit/d4a2d71dbb33b90847f96a5c247452119e931294))
* remove memory leaks ([1155d13](https://github.com/mrpilot2/aide/commit/1155d137e6e94ea1bb18179e2ade6fe4253a4d8b))

## [0.2.1](https://github.com/mrpilot2/aide/compare/v0.2.0...v0.2.1) (2022-12-28)


### Bug Fixes

* run github-release on main branch ([97316a2](https://github.com/mrpilot2/aide/commit/97316a2d8972168faddf7408f11e0ae79c28952b))

## [0.2.0](https://github.com/mrpilot2/aide/compare/v0.1.1...v0.2.0) (2022-12-28)


### Features

* **about:** add logo ([a362268](https://github.com/mrpilot2/aide/commit/a3622687bf8c44319cccd07533bc3fe40b16df03))
* **about:** add menu item to select about dialog ([c8ab3e2](https://github.com/mrpilot2/aide/commit/c8ab3e24f61c00ba5c50b4e2ca881025f6c88b85))
* **about:** add What's new link ([a14a5a1](https://github.com/mrpilot2/aide/commit/a14a5a170dce9fb3ef976cd7d4454e059f9a2756))
* **about:** implementation of about dialog ([f43dd37](https://github.com/mrpilot2/aide/commit/f43dd3784bbd8d12e5f98b19b2f5cec689bfb517))
* **about:** set parent window ([e57231c](https://github.com/mrpilot2/aide/commit/e57231c82a22dcc0d4ace7873589d3e82d5aace0))
* **Logger:** make log level configurable ([e522e61](https://github.com/mrpilot2/aide/commit/e522e614eb68530ef1a7d45859dd0651e04cdf41))


### Bug Fixes

* release-please shall run on default branch ([ffeefae](https://github.com/mrpilot2/aide/commit/ffeefaebc25b7b4176eb1bded60a15f1ecc490be))

## [0.2.0](https://github.com/mrpilot2/aide/compare/v0.1.1...v0.2.0) (2022-12-28)


### Features

* **about:** add logo ([a362268](https://github.com/mrpilot2/aide/commit/a3622687bf8c44319cccd07533bc3fe40b16df03))
* **about:** add menu item to select about dialog ([c8ab3e2](https://github.com/mrpilot2/aide/commit/c8ab3e24f61c00ba5c50b4e2ca881025f6c88b85))
* **about:** add What's new link ([a14a5a1](https://github.com/mrpilot2/aide/commit/a14a5a170dce9fb3ef976cd7d4454e059f9a2756))
* **about:** implementation of about dialog ([f43dd37](https://github.com/mrpilot2/aide/commit/f43dd3784bbd8d12e5f98b19b2f5cec689bfb517))
* **about:** set parent window ([e57231c](https://github.com/mrpilot2/aide/commit/e57231c82a22dcc0d4ace7873589d3e82d5aace0))

## [0.1.1](https://github.com/mrpilot2/aide/compare/v0.1.0...v0.1.1) (2022-07-30)


### Bug Fixes

* remove wrong if condition ([33aff8e](https://github.com/mrpilot2/aide/commit/33aff8e74af9b663a9a2c118b0679ff652c556c5))

## [0.1.0](https://github.com/mrpilot2/aide/compare/v0.0.2...v0.1.0) (2022-07-30)


### Features

* create deploy workflow ([9b9ad1b](https://github.com/mrpilot2/aide/commit/9b9ad1bc6d5bf22576d5a7585a3f10610d57c749))

## [0.0.2](https://github.com/mrpilot2/aide/compare/v0.0.1...v0.0.2) (2022-07-30)


### Bug Fixes

* branch ([571909b](https://github.com/mrpilot2/aide/commit/571909b3cac70452a0e65bf0f155e03e6c17ac04))

## [0.0.1](https://github.com/mrpilot2/aide/compare/v0.0.0...v0.0.1) (2022-07-30)


### Bug Fixes

* action name ([7400ee9](https://github.com/mrpilot2/aide/commit/7400ee956609c6657c385f7900850e5c6e7ceecb))
* add new action ([4b02459](https://github.com/mrpilot2/aide/commit/4b0245927dca574f0ec8a52a1a61f788180a663b))
* branch ([571909b](https://github.com/mrpilot2/aide/commit/571909b3cac70452a0e65bf0f155e03e6c17ac04))
* release type ([99826e9](https://github.com/mrpilot2/aide/commit/99826e9e1361f99a51ff94c0e335d37cd8ed4224))
* token name ([82d891d](https://github.com/mrpilot2/aide/commit/82d891d824af42e14b480900f6867b1c9c95014e))
* workflow file ([bb07c06](https://github.com/mrpilot2/aide/commit/bb07c06212b63ed4074c598aa4438c7622c57c06))


### Miscellaneous Chores

* release 0.0.1 ([c7e2b24](https://github.com/mrpilot2/aide/commit/c7e2b240c05fa1de756a59e55e43e8f8bcdb115f))
