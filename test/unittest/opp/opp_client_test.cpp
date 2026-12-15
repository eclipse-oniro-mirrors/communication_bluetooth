/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <functional>
#include <string>
#include <vector>
#include "bluetooth_opp.h"
#include "bluetooth_remote_device.h"
#include "bluetooth_host.h"
#include "bluetooth_log.h"
#include "btcommon/timer_manager.h"
#include "thread_util.h"
#include "opp_obex_client.h"
#include "opp_def.h"
#include "obex_def.h"
#include "opp_service_impl.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::bluetooth;

namespace OHOS {
namespace Bluetooth {
using namespace std;

static string g_filePath = "/data/service/el1/public/bluetooth/bluetooth_audio_manager_config.xml";
static BluetoothHost *host_;
constexpr int TIME = 2;
constexpr int MTU = 300;
constexpr int FILELEN = 5;
static std::unique_ptr<OppObexClient> oppClient_ {nullptr};

class OppClientTest : public testing::Test {
public:
    OppClientTest();
    ~OppClientTest();
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();

private:
};

OppClientTest::OppClientTest()
{
}

OppClientTest::~OppClientTest()
{
}

void OppClientTest::SetUpTestCase(void)
{
    HILOGI("SetUpTestCase start");
    host_ = &BluetoothHost::GetDefaultHost();

    bool isBleEnable = host_->IsBleEnabled();
    bool isBrEnable = host_->IsBrEnabled();
    HILOGI("isBleEnable = %{public}d, isBrEnable = %{public}d", isBleEnable, isBrEnable);

    if (!isBrEnable) {
        host_->EnableBle();
        host_->EnableBt();
        sleep(TIME);
    }

    HILOGI("SetUpTestCase end");
}

void OppClientTest::TearDownTestCase(void)
{
}

void OppClientTest::SetUp()
{
    std::shared_ptr<ObexClientConfig> obexConfig = std::make_shared<ObexClientConfig>();
    obexConfig->addr = "11:22:33:44:55:66";
    obexConfig->l2capLocalPsm = OPP_L2CAP_PSM;
    obexConfig->l2capPsm = OPP_L2CAP_PSM;
    obexConfig->rfCommChannel = OPP_RFCOMM_CHANNEL;
    obexConfig->serviceUUID = "00001105-0000-1000-8000-00805F9B34FB";
    oppClient_ = std::make_unique<OppObexClient>(obexConfig, nullptr);
    auto device = std::make_shared<ObexSocketDevice>(-1, 0, 0, SocketType::TYPE_RFCOMM, "11:22:33:44:55:66");
    std::shared_ptr<ObexServerTransport> transport = std::make_shared<ObexServerTransport>(device);
    oppClient_->clientSession_ = std::make_shared<ObexClientSession>(transport, nullptr);
}

void OppClientTest::TearDown()
{
    oppClient_ = nullptr;
}

/*
 * @tc.number: OPP_ModuleTest_Connect_00100
 * @tc.name: Connect
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_Connect_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_Connect_00100 start");
    oppClient_->Connect(nullptr);
    oppClient_->Disconnect(true);
    oppClient_->DisconnectLocal(false);
    EXPECT_TRUE(oppClient_->clientSession_ == nullptr);
    HILOGI("OPP_ModuleTest_Connect_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_RecvSocketDevice_00100
 * @tc.name: RecvSocketDevice
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_RecvSocketDevice_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_RecvSocketDevice_00100 start");
    EXPECT_EQ(oppClient_->RecvSocketDevice(SocketType::TYPE_L2CAP), nullptr);
    HILOGI("OPP_ModuleTest_RecvSocketDevice_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileHeader_00100
 * @tc.name: SendFileHeader
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_SendFileHeader_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileHeader_00100 start");
    oppClient_->SendFileHeader(nullptr, nullptr, nullptr);
    std::shared_ptr<IOppTransferInformation> fileInfo = std::make_shared<IOppTransferInformation>();
    fileInfo->SetTotalBytes(1);
    fileInfo->SetFileName("test.jpg");
    fileInfo->SetFileType("jpg");
    oppClient_->SendFileHeader(nullptr, fileInfo, nullptr);
    EXPECT_EQ(fileInfo->GetTotalBytes(), 1);
    HILOGI("OPP_ModuleTest_SendFileHeader_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_OnPutDateAvailableResp_00100
 * @tc.name: OnPutDateAvailableResp
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_OnPutDateAvailableResp_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_OnPutDateAvailableResp_00100 start");
    ObexHeader obexHeader;
    obexHeader.SetConnectionId(1);
    uint8_t responseCode = ResponseCodes::OBEX_HTTP_OK;
    oppClient_->OnPutDateAvailableResp(obexHeader, responseCode);
    EXPECT_FALSE(oppClient_->clientSession_->IsBusy());
    HILOGI("OPP_ModuleTest_OnPutDateAvailableResp_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_SetBusy_00100
 * @tc.name: SetBusy
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_SetBusy_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SetBusy_00100 start");
    oppClient_->SetBusy(true);
    EXPECT_TRUE(oppClient_->clientSession_->IsBusy());
    oppClient_->SetBusy(false);
    EXPECT_FALSE(oppClient_->clientSession_->IsBusy());
    HILOGI("OPP_ModuleTest_SetBusy_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_CancelSendFile_00100
 * @tc.name: CancelSendFile
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_CancelSendFile_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_CancelSendFile_00100 start");
    ObexHeader obexHeader;
    obexHeader.SetConnectionId(1);
    oppClient_->OnActionCompleted(obexHeader, ResponseCodes::OBEX_HTTP_OK);
    oppClient_->OnActionCompleted(obexHeader, ResponseCodes::OBEX_HTTP_FORBIDDEN);
    oppClient_->OnActionCompleted(obexHeader, ResponseCodes::OBEX_HTTP_NOT_ACCEPTABLE);
    oppClient_->OnBusy(true);
    oppClient_->OnBusy(false);
    EXPECT_EQ(oppClient_->CancelSendFile(false), RET_NO_ERROR);
    HILOGI("OPP_ModuleTest_CancelSendFile_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_Abort_00100
 * @tc.name: Abort
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_Abort_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_Abort_00100 start");
    oppClient_->Abort();
    oppClient_->SendAbortRequest();
    EXPECT_EQ(oppClient_->CheckBeforeRequest(1), false);
    HILOGI("OPP_ModuleTest_Abort_00100 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileOneBody_00100
 * @tc.name: SendFileOneBody
 * @tc.desc:
 */
HWTEST_F(OppClientTest, OPP_ModuleTest_SendFileOneBody_00100, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileOneBody_00100 start");
    ObexHeader obexHeader;
    obexHeader.SetResponseCode(ResponseCodes::OBEX_HTTP_CONTINUE);
    OppServiceImpl *oppServiceImpl = new OppServiceImpl;
    std::shared_ptr<ObexClientConfig> obexConfig = std::make_shared<ObexClientConfig>();
    obexConfig->addr = "11:22:33:44:55:66";
    obexConfig->l2capLocalPsm = OPP_L2CAP_PSM;
    obexConfig->l2capPsm = OPP_L2CAP_PSM;
    obexConfig->rfCommChannel = OPP_RFCOMM_CHANNEL;
    obexConfig->serviceUUID = "00001105-0000-1000-8000-00805F9B34FB";
    std::unique_ptr<OppObexClient> oppClient = std::make_unique<OppObexClient>(obexConfig, oppServiceImpl);
    oppClient->SendFileOneBody();
    oppClient->Disconnect(false);
    uint8_t responseCode = obexHeader.GetResponseCode();
    EXPECT_EQ(responseCode, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_CONTINUE));
    HILOGI("OPP_ModuleTest_SendFileOneBody_00100 end");
}

namespace {
constexpr uint32_t TEST_CLIENT_MTU = 8;
constexpr uint64_t TEST_FILE_LEN = 32;
constexpr size_t READ_BUFFER_SIZE = 8;

std::vector<uint8_t> MakePutResponse(uint8_t responseCode)
{
    return {responseCode, 0, static_cast<uint8_t>(HEADER_PREFIX_LENGTH)};
}

class OppTestResponseHandler : public ObexResponseHandler {
public:
    virtual ~OppTestResponseHandler() = default;
    void OnConnectResp(ObexHeader &, uint8_t) override {}
    void OnPutDateAvailableResp(ObexHeader &, uint8_t) override
    {
        putResponseCount_++;
    }
    void OnDisConnectResp(ObexHeader &, uint8_t) override {}
    void OnAbortResp() override {}

    int putResponseCount_ = 0;
};

class OppTestBodyObject : public ObexBodyObject {
public:
    explicit OppTestBodyObject(size_t packetSize) : packetSize_(packetSize) {}
    void OpenFile(const int fileFd) override
    {
        fd_ = fileFd;
    }
    int Close() override
    {
        fd_ = -1;
        return RET_NO_ERROR;
    }
    size_t Read(uint8_t *buf, size_t bufLen) override
    {
        readCount_++;
        if (readHook_ != nullptr) {
            readHook_();
        }
        if (buf != nullptr && bufLen > 0) {
            buf[0] = 0;
        }
        return bufLen < packetSize_ ? bufLen : packetSize_;
    }
    size_t Write(const uint8_t *, size_t bufLen) override
    {
        return bufLen;
    }
    bool IsReadFinished() override
    {
        return readCount_ >= finishAfterReads_;
    }

    size_t packetSize_ = 1;
    int finishAfterReads_ = 1;
    int readCount_ = 0;
    int fd_ = -1;
    std::function<void()> readHook_ = nullptr;
};

class OppTempFile {
public:
    explicit OppTempFile(const std::string &path) : path_(path) {}
    ~OppTempFile()
    {
        if (fd_ != -1) {
            close(fd_);
            fd_ = -1;
        }
        unlink(path_.c_str());
    }
    int Create(const std::string &content)
    {
        fd_ = open(path_.c_str(), O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
        if (fd_ == -1) {
            return -1;
        }
        if (!content.empty() &&
            write(fd_, content.data(), content.size()) != static_cast<ssize_t>(content.size())) {
            close(fd_);
            fd_ = -1;
            return -1;
        }
        if (lseek(fd_, 0, SEEK_SET) == -1) {
            close(fd_);
            fd_ = -1;
            return -1;
        }
        return fd_;
    }
    int ReleaseFd()
    {
        int fd = fd_;
        fd_ = -1;
        return fd;
    }

private:
    int fd_ = -1;
    std::string path_;
};

class OppClientBranchTest : public testing::Test {
public:
    OppClientBranchTest() = default;
    ~OppClientBranchTest() override = default;
    void SetUp() override;
    void TearDown() override;

protected:
    std::shared_ptr<OppObexClient> MakeClient(const std::string &addr);
    std::shared_ptr<ObexClientSession> MakeSimpleSession(const std::string &addr,
        std::shared_ptr<ObexResponseHandler> handler = nullptr);
    bool SetupLoopbackSession(const std::string &addr, const std::vector<std::vector<uint8_t>> &responses,
        std::shared_ptr<ObexResponseHandler> handler);
    void SetupSendObjects(const std::shared_ptr<OppTestBodyObject> &body,
        const std::shared_ptr<ObexHeader> &bodyHeader, uint64_t fileLen);

    std::shared_ptr<OppServiceImpl> service_ = nullptr;
    std::shared_ptr<OppObexClient> client_ = nullptr;
    std::shared_ptr<ObexClientSession> session_ = nullptr;
    std::shared_ptr<ObexServerTransport> transport_ = nullptr;
    std::shared_ptr<ObexSocketDevice> device_ = nullptr;
    std::shared_ptr<OppTestResponseHandler> handler_ = nullptr;
    int peerFd_ = -1;
};

void OppClientBranchTest::SetUp()
{
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_OPP, ThreadUtil::NOT_SWITCH_THREAD);
    service_ = std::make_shared<OppServiceImpl>();
}

void OppClientBranchTest::TearDown()
{
    client_.reset();
    session_.reset();
    transport_.reset();
    device_.reset();
    if (peerFd_ != -1) {
        close(peerFd_);
        peerFd_ = -1;
    }
    handler_.reset();
    service_.reset();
    ThreadUtil::GetInstance().ChangeThreadState(THREAD_ID_OPP, ThreadUtil::ENABLED);
}

std::shared_ptr<OppObexClient> OppClientBranchTest::MakeClient(const std::string &addr)
{
    auto config = std::make_shared<ObexClientConfig>();
    config->addr = addr;
    config->l2capLocalPsm = static_cast<uint16_t>(OPP_L2CAP_PSM);
    config->l2capPsm = static_cast<uint16_t>(OPP_L2CAP_PSM);
    config->rfCommChannel = static_cast<uint16_t>(OPP_RFCOMM_CHANNEL);
    config->serviceUUID = "00001105-0000-1000-8000-00805F9B34FB";
    client_ = std::make_shared<OppObexClient>(config, service_.get());
    return client_;
}

std::shared_ptr<ObexClientSession> OppClientBranchTest::MakeSimpleSession(const std::string &addr,
    std::shared_ptr<ObexResponseHandler> handler)
{
    auto device = std::make_shared<ObexSocketDevice>(-1, MAX_PACKET_SIZE, MAX_PACKET_SIZE,
        SocketType::TYPE_RFCOMM, addr);
    auto transport = std::make_shared<ObexServerTransport>(device);
    session_ = std::make_shared<ObexClientSession>(transport, handler);
    return session_;
}

bool OppClientBranchTest::SetupLoopbackSession(const std::string &addr,
    const std::vector<std::vector<uint8_t>> &responses, std::shared_ptr<ObexResponseHandler> handler)
{
    int fds[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
        return false;
    }
    for (const auto &response : responses) {
        if (write(fds[0], response.data(), response.size()) != static_cast<ssize_t>(response.size())) {
            close(fds[0]);
            fds[0] = -1;
            close(fds[1]);
            fds[1] = -1;
            return false;
        }
    }
    peerFd_ = fds[0];
    device_ = std::make_shared<ObexSocketDevice>(fds[1], MAX_PACKET_SIZE, MAX_PACKET_SIZE,
        SocketType::TYPE_RFCOMM, addr);
    transport_ = std::make_shared<ObexServerTransport>(device_);
    session_ = std::make_shared<ObexClientSession>(transport_, handler);
    return true;
}

void OppClientBranchTest::SetupSendObjects(const std::shared_ptr<OppTestBodyObject> &body,
    const std::shared_ptr<ObexHeader> &bodyHeader, uint64_t fileLen)
{
    client_->fileObject_ = std::make_shared<OppSendFileBodyObject>();
    session_->sendObject_ = std::make_shared<ObexClientSendObject>(bodyHeader, body,
        TEST_CLIENT_MTU, fileLen);
}

/*
 * @tc.number: OPP_ModuleTest_SendFileBodyLoop_00200
 * @tc.name: SendFileBody loop and invalid body header
 * @tc.desc: Verify the send loop finishes after multiple chunks and stops when the body header is missing
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_SendFileBodyLoop_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileBodyLoop_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    client->clientSession_ = MakeSimpleSession(addr);
    auto body = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    body->finishAfterReads_ = 2;
    SetupSendObjects(body, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    auto sendObject = session_->sendObject_;
    client->SendFileBody();
    EXPECT_EQ(body->readCount_, 2);
    EXPECT_TRUE(sendObject->IsDone());
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_WAITING_END);
    EXPECT_NE(session_->GetSendObject(), nullptr);

    auto emptyHeaderBody = std::make_shared<OppTestBodyObject>(
        static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    emptyHeaderBody->finishAfterReads_ = 2;
    client->fileObject_ = std::make_shared<OppSendFileBodyObject>();
    session_->sendObject_ = std::make_shared<ObexClientSendObject>(nullptr, emptyHeaderBody, TEST_CLIENT_MTU,
        TEST_FILE_LEN);
    client->SendFileBody();
    EXPECT_EQ(emptyHeaderBody->readCount_, 0);
    EXPECT_NE(session_->GetSendObject(), nullptr);
    HILOGI("OPP_ModuleTest_SendFileBodyLoop_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileBodyAbort_00200
 * @tc.name: SendFileBody abort paths
 * @tc.desc: Verify the send loop releases the sent object and reports failure on start or read cancellation
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_SendFileBodyAbort_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileBodyAbort_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    client->clientSession_ = MakeSimpleSession(addr);
    auto body = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    body->finishAfterReads_ = 2;
    SetupSendObjects(body, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    client->sendAbort_ = true;
    client->SendFileBody();
    EXPECT_EQ(body->readCount_, 0);
    EXPECT_EQ(session_->GetSendObject(), nullptr);
    EXPECT_FALSE(client->sendAbort_);

    auto hookedBody = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    hookedBody->finishAfterReads_ = 2;
    hookedBody->readHook_ = [&client]() { client->sendAbort_ = true; };
    SetupSendObjects(hookedBody, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    client->SendFileBody();
    EXPECT_EQ(hookedBody->readCount_, 1);
    EXPECT_EQ(session_->GetSendObject(), nullptr);
    EXPECT_FALSE(client->sendAbort_);
    HILOGI("OPP_ModuleTest_SendFileBodyAbort_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileOneBodyLoop_00200
 * @tc.name: SendFileOneBody multi round loop
 * @tc.desc: Verify single-body mode completes multi-round sending on CONTINUE and OK responses
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_SendFileOneBodyLoop_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileOneBodyLoop_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    handler_ = std::make_shared<OppTestResponseHandler>();
    ASSERT_TRUE(SetupLoopbackSession(addr,
        {MakePutResponse(static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_CONTINUE)),
         MakePutResponse(static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK))}, handler_));
    client->clientSession_ = session_;
    auto body = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    body->finishAfterReads_ = 2;
    SetupSendObjects(body, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    client->SendFileOneBody();
    EXPECT_EQ(body->readCount_, 2);
    EXPECT_EQ(handler_->putResponseCount_, 2);
    EXPECT_EQ(client->replyHeader_.GetResponseCode(), static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK));
    EXPECT_TRUE(client->isFirstFileBody_.load());
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_WAITING_END);
    HILOGI("OPP_ModuleTest_SendFileOneBodyLoop_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileOneBodyStop_00200
 * @tc.name: SendFileOneBody stop on non continue response
 * @tc.desc: Verify the single-body send loop stops when the response is no longer CONTINUE
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_SendFileOneBodyStop_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileOneBodyStop_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    handler_ = std::make_shared<OppTestResponseHandler>();
    ASSERT_TRUE(SetupLoopbackSession(addr,
        {MakePutResponse(static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK))}, handler_));
    client->clientSession_ = session_;
    auto body = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    body->finishAfterReads_ = 5;
    SetupSendObjects(body, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    client->SendFileOneBody();
    EXPECT_EQ(body->readCount_, 1);
    EXPECT_EQ(handler_->putResponseCount_, 1);
    EXPECT_EQ(client->replyHeader_.GetResponseCode(), static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK));
    EXPECT_TRUE(client->isFirstFileBody_.load());
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_IDLE);
    HILOGI("OPP_ModuleTest_SendFileOneBodyStop_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileOneBodyAbort_00200
 * @tc.name: SendFileOneBody abort paths
 * @tc.desc: Verify single-body mode stops sending on start or read cancellation
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_SendFileOneBodyAbort_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileOneBodyAbort_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    client->clientSession_ = MakeSimpleSession(addr);
    auto body = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    body->finishAfterReads_ = 2;
    SetupSendObjects(body, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    client->sendAbort_ = true;
    client->SendFileOneBody();
    EXPECT_EQ(body->readCount_, 0);
    EXPECT_EQ(session_->GetSendObject(), nullptr);
    EXPECT_FALSE(client->sendAbort_);

    auto hookedBody = std::make_shared<OppTestBodyObject>(static_cast<size_t>(TEST_CLIENT_MTU - HEADER_PREFIX_LENGTH));
    hookedBody->finishAfterReads_ = 5;
    hookedBody->readHook_ = [&client]() { client->sendAbort_ = true; };
    SetupSendObjects(hookedBody, std::make_shared<ObexHeader>(), TEST_FILE_LEN);
    client->SendFileOneBody();
    EXPECT_EQ(hookedBody->readCount_, 1);
    EXPECT_EQ(session_->GetSendObject(), nullptr);
    EXPECT_FALSE(client->sendAbort_);
    HILOGI("OPP_ModuleTest_SendFileOneBodyAbort_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_ResponseAction_00200
 * @tc.name: OnActionCompleted response matrix
 * @tc.desc: Verify action branches for response and transfer states finish correctly
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_ResponseAction_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_ResponseAction_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    client->clientSession_ = MakeSimpleSession(addr);
    client->fileObject_ = std::make_shared<OppSendFileBodyObject>();
    ObexHeader reply;
    client->status_ = OPP_OBEX_STATUS_WAITING_END;
    client->OnActionCompleted(reply, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_CONTINUE));
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_IDLE);

    client->status_ = OPP_OBEX_STATUS_WAITING_END;
    client->OnActionCompleted(reply, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK));
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_IDLE);

    client->status_ = OPP_OBEX_STATUS_WAITING_CONTINUE;
    session_->isSupportSrm_ = true;
    client->OnActionCompleted(reply, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK));
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_WAITING_CONTINUE);

    session_->isSupportSrm_ = false;
    client->isFirstFileBody_ = true;
    client->OnActionCompleted(reply, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK));
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_WAITING_CONTINUE);

    client->isFirstFileBody_ = false;
    client->OnActionCompleted(reply, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_OK));
    EXPECT_EQ(client->status_, OPP_OBEX_STATUS_WAITING_CONTINUE);

    client->status_ = OPP_OBEX_STATUS_WAITING_CONTINUE;
    client->OnActionCompleted(reply, static_cast<uint8_t>(ResponseCodes::OBEX_HTTP_FORBIDDEN));
    EXPECT_TRUE(client->fileObject_ == nullptr);
    HILOGI("OPP_ModuleTest_ResponseAction_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_CancelSendFile_00200
 * @tc.name: CancelSendFile and DisconnectLocal combinations
 * @tc.desc: Verify session and cancel flags for immediate cancel, deferred cancel and local disconnect
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_CancelSendFile_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_CancelSendFile_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    client->clientSession_ = MakeSimpleSession(addr);
    EXPECT_EQ(client->CancelSendFile(false), RET_NO_ERROR);
    EXPECT_TRUE(client->sendAbort_);
    client->sendAbort_ = false;
    session_->sendObject_ = std::make_shared<ObexClientSendObject>(std::make_shared<ObexHeader>(), nullptr,
        TEST_CLIENT_MTU, TEST_FILE_LEN);
    EXPECT_EQ(client->CancelSendFile(true), RET_NO_ERROR);
    EXPECT_TRUE(client->sendAbort_);
    EXPECT_EQ(session_->GetSendObject(), nullptr);

    client->clientSession_ = nullptr;
    client->socketFd_ = 0;
    client->OnBusy(false);
    client->DisconnectLocal(true);
    EXPECT_EQ(client->clientSession_, nullptr);
    EXPECT_EQ(client->socketFd_, -1);

    client->clientSession_ = session_;
    client->socketFd_ = 0;
    client->DisconnectLocal(false);
    EXPECT_EQ(client->clientSession_, nullptr);
    EXPECT_EQ(client->socketFd_, -1);
    client->clientSession_ = session_;
    client->OnBusy(true);
    client->OnBusy(false);
    EXPECT_FALSE(client->isBusy_);
    HILOGI("OPP_ModuleTest_CancelSendFile_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_AbortSwitch_00200
 * @tc.name: Abort and CheckBeforeRequest branches
 * @tc.desc: Verify cancel flow, ABORT request sending and pre-operation state checks
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_AbortSwitch_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_AbortSwitch_00200 start");
    const std::string addr = "11:22:33:44:55:66";
    auto client = MakeClient(addr);
    client->clientSession_ = MakeSimpleSession(addr);
    client->isProcessing_ = true;
    client->clientSession_ = nullptr;
    client->Abort();
    EXPECT_FALSE(client->isWaitingSendAbort_);

    client->clientSession_ = session_;
    client->isProcessing_ = true;
    session_->lastOpeId_ = OBEX_OPCODE_PUT;
    client->isWaitingSendAbort_ = false;
    client->isAbortSended_ = false;
    client->Abort();
    EXPECT_TRUE(client->isWaitingSendAbort_);

    client->isWaitingSendAbort_ = false;
    client->isAbortSended_ = false;
    session_->lastOpeId_ = OBEX_OPCODE_SESSION;
    client->Abort();
    EXPECT_FALSE(client->isWaitingSendAbort_);

    client->isProcessing_ = true;
    client->isAbortSended_ = false;
    client->SendAbortRequest();
    EXPECT_FALSE(client->isAbortSended_);

    client->isProcessing_ = false;
    client->isObexConnected_ = true;
    client->clientSession_ = nullptr;
    client->SendAbortRequest();
    EXPECT_FALSE(client->isAbortSended_);

    client->clientSession_ = session_;
    client->SendAbortRequest();
    EXPECT_TRUE(client->isAbortSended_);

    client->isProcessing_ = false;
    client->isObexConnected_ = false;
    EXPECT_TRUE(client->CheckBeforeRequest(OBEX_OPCODE_CONNECT));
    EXPECT_TRUE(client->CheckBeforeRequest(OBEX_OPCODE_SESSION));
    EXPECT_FALSE(client->CheckBeforeRequest(OBEX_OPCODE_DISCONNECT));
    EXPECT_FALSE(client->CheckBeforeRequest(OBEX_OPCODE_PUT));
    client->isObexConnected_ = true;
    EXPECT_FALSE(client->CheckBeforeRequest(OBEX_OPCODE_CONNECT));
    EXPECT_TRUE(client->CheckBeforeRequest(OBEX_OPCODE_SESSION));
    EXPECT_TRUE(client->CheckBeforeRequest(OBEX_OPCODE_DISCONNECT));
    EXPECT_TRUE(client->CheckBeforeRequest(OBEX_OPCODE_PUT));
    client->isProcessing_ = true;
    EXPECT_FALSE(client->CheckBeforeRequest(OBEX_OPCODE_SESSION));
    HILOGI("OPP_ModuleTest_AbortSwitch_00200 end");
}

/*
 * @tc.number: OPP_ModuleTest_SendFileBodyObject_00200
 * @tc.name: OppSendFileBodyObject read boundary and close
 * @tc.desc: Verify the file body object truncates reads by remaining length, tracks completion and closes the file
 */
HWTEST_F(OppClientBranchTest, OPP_ModuleTest_SendFileBodyObject_00200, TestSize.Level1)
{
    HILOGI("OPP_ModuleTest_SendFileBodyObject_00200 start");
    std::string bodyPath = "/data/local/tmp/opp_client_body_test_" + std::to_string(getpid()) + ".bin";
    OppTempFile tempFile(bodyPath);
    const std::string content = "OPP";
    ASSERT_NE(tempFile.Create(content), -1);
    auto body = std::make_shared<OppSendFileBodyObject>(tempFile.ReleaseFd(), "opp.txt");
    uint8_t buffer[READ_BUFFER_SIZE] = {0};
    EXPECT_EQ(body->Read(buffer, 1), static_cast<size_t>(1));
    EXPECT_FALSE(body->IsReadFinished());
    EXPECT_EQ(body->Read(buffer, READ_BUFFER_SIZE), content.size() - 1);
    EXPECT_TRUE(body->IsReadFinished());
    EXPECT_EQ(body->GetFileSize(), content.size());
    EXPECT_EQ(body->GetFileSendSize(), content.size());
    EXPECT_EQ(body->Close(), RET_NO_ERROR);

    std::string emptyPath = "/data/local/tmp/opp_client_body_empty_" + std::to_string(getpid()) + ".bin";
    OppTempFile emptyFile(emptyPath);
    ASSERT_NE(emptyFile.Create(""), -1);
    auto emptyBody = std::make_shared<OppSendFileBodyObject>(emptyFile.ReleaseFd(), "empty.txt");
    EXPECT_EQ(emptyBody->Read(buffer, READ_BUFFER_SIZE), static_cast<size_t>(0));
    EXPECT_TRUE(emptyBody->IsReadFinished());

    OppSendFileBodyObject defaultBody;
    EXPECT_EQ(defaultBody.Read(buffer, READ_BUFFER_SIZE), static_cast<size_t>(0));
    EXPECT_EQ(defaultBody.Close(), RET_NO_ERROR);
    HILOGI("OPP_ModuleTest_SendFileBodyObject_00200 end");
}
}  // namespace
}  // namespace Bluetooth
}  // namespace OHOS
